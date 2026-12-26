#ifndef FASTDIAM_CORE_VALUECODEC_HPP
#define FASTDIAM_CORE_VALUECODEC_HPP

#include <algorithm>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <span>
#include <string_view>
#include <type_traits>

#include <yautils/allocators/arena.hpp>
#include <yautils/expected.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/avpView.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
template <class>
inline constexpr bool alwaysFalse = false;

[[nodiscard]] inline AvpContext avpContextFromView(const AvpView& avp) noexcept
{
    return AvpContext {
        .key            = AvpKey {.code = avp.code, .vendor = avp.vendor},
        .flags          = avp.flags,
        .declaredLength = avp.length,
        .offset         = static_cast<std::uint32_t>(avp.offset),
        .availableBytes = static_cast<std::uint32_t>(avp.value.size()),
    };
}

[[nodiscard]] inline std::uint64_t loadBigEndian64(std::span<const std::byte> bytes) noexcept
{
    return std::accumulate(bytes.begin(),
                           bytes.end(),
                           std::uint64_t {},
                           [](std::uint64_t value, std::byte byte)
                           { return (value << 8U) | std::to_integer<std::uint64_t>(byte); });
}

[[nodiscard]] inline std::optional<std::span<const std::byte>> copyToArena(yautils::allocators::Arena& arena,
                                                                           std::span<const std::byte>  bytes) noexcept
{
    if (bytes.empty())
    {
        return std::span<const std::byte> {};
    }
    auto* target = arena.allocate(bytes.size(), alignof(std::byte));
    if (target == nullptr)
    {
        return std::nullopt;
    }
    std::ranges::copy(bytes, target);
    return std::span<const std::byte> {target, bytes.size()};
}
}  // namespace details

template <class ValueT>
[[nodiscard]] inline yautils::Expected<ValueT, DecodeError> decodeAvpValue(const DiamHeader&           header,
                                                                           const AvpView&              avp,
                                                                           yautils::allocators::Arena& arena)
{
    auto invalidValue = [&header, &avp]() -> yautils::Expected<ValueT, DecodeError>
    {
        return yautils::Expected<ValueT, DecodeError>(yautils::makeUnexpected(
            details::makeDecodeError<InvalidAvpValueError>(header, details::avpContextFromView(avp))));
    };

    auto outOfMemory = [&header, &avp]() -> yautils::Expected<ValueT, DecodeError>
    {
        return yautils::Expected<ValueT, DecodeError>(
            yautils::makeUnexpected(details::makeDecodeError<OutOfMemoryError>(header, avp.value.size())));
    };

    if constexpr (std::is_same_v<ValueT, Unsigned32>)
    {
        if (avp.value.size() != 4)
        {
            return invalidValue();
        }
        return details::loadBigEndian(avp.value);
    }
    else if constexpr (std::is_same_v<ValueT, Unsigned64>)
    {
        if (avp.value.size() != 8)
        {
            return invalidValue();
        }
        return details::loadBigEndian64(avp.value);
    }
    else if constexpr (std::is_same_v<ValueT, Integer32>)
    {
        if (avp.value.size() != 4)
        {
            return invalidValue();
        }
        return std::bit_cast<Integer32>(details::loadBigEndian(avp.value));
    }
    else if constexpr (std::is_same_v<ValueT, Integer64>)
    {
        if (avp.value.size() != 8)
        {
            return invalidValue();
        }
        return std::bit_cast<Integer64>(details::loadBigEndian64(avp.value));
    }
    else if constexpr (std::is_same_v<ValueT, Float32>)
    {
        if (avp.value.size() != 4)
        {
            return invalidValue();
        }
        return std::bit_cast<Float32>(details::loadBigEndian(avp.value));
    }
    else if constexpr (std::is_same_v<ValueT, Float64>)
    {
        if (avp.value.size() != 8)
        {
            return invalidValue();
        }
        return std::bit_cast<Float64>(details::loadBigEndian64(avp.value));
    }
    else if constexpr (StringValue<ValueT>)
    {
        const auto copied = details::copyToArena(arena, avp.value);
        if (not copied.has_value())
        {
            return outOfMemory();
        }
        if (copied->empty())
        {
            return ValueT {};
        }
        return ValueT {std::string_view(reinterpret_cast<const char*>(copied->data()), copied->size())};
    }
    else if constexpr (OctetStringValue<ValueT>)
    {
        const auto copied = details::copyToArena(arena, avp.value);
        if (not copied.has_value())
        {
            return outOfMemory();
        }
        return ValueT {*copied};
    }
    else if constexpr (std::is_same_v<ValueT, Address>)
    {
        if (avp.value.size() < 2)
        {
            return invalidValue();
        }
        const auto familyValue = static_cast<std::uint16_t>(details::loadBigEndian(avp.value.first(2)));
        if ((familyValue == 1 and avp.value.size() != 6) or (familyValue == 2 and avp.value.size() != 18))
        {
            return invalidValue();
        }
        const auto copied = details::copyToArena(arena, avp.value.subspan(2));
        if (not copied.has_value())
        {
            return outOfMemory();
        }
        return ValueT {static_cast<AddressFamily>(familyValue), *copied};
    }
    else if constexpr (std::is_same_v<ValueT, Time>)
    {
        if (avp.value.size() != 4)
        {
            return invalidValue();
        }
        return Time {details::loadBigEndian(avp.value)};
    }
    else if constexpr (std::is_enum_v<ValueT>)
    {
        using UnderlyingType = std::underlying_type_t<ValueT>;
        static_assert(sizeof(UnderlyingType) == 4);
        if (avp.value.size() != 4)
        {
            return invalidValue();
        }
        if constexpr (std::is_signed_v<UnderlyingType>)
        {
            return static_cast<ValueT>(std::bit_cast<std::int32_t>(details::loadBigEndian(avp.value)));
        }
        else
        {
            return static_cast<ValueT>(details::loadBigEndian(avp.value));
        }
    }
    else
    {
        static_assert(details::alwaysFalse<ValueT>, "decodeAvpValue does not support this value type");
        return invalidValue();
    }
}
}  // namespace fastdiam

#endif
