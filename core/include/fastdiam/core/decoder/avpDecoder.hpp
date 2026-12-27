#ifndef FASTDIAM_CORE_DECODER_AVPDECODER_HPP
#define FASTDIAM_CORE_DECODER_AVPDECODER_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <numeric>
#include <optional>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include <yautils/expected.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/decoder/avpFrameMeta.hpp>
#include <fastdiam/core/decoder/avpSchema.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/message.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
[[nodiscard]] inline AvpContext avpContextFromView(const AvpFrameMeta& avp) noexcept
{
    return AvpContext {
        AvpKey {avp.code(), avp.vendor()},
        avp.flags(),
        avp.length(),
        static_cast<std::uint32_t>(avp.offset()),
        avp.length()
    };
}

template <class ValueT>
[[nodiscard]] yautils::Expected<ValueT, ErrorPtr> invalidAvpValue(const DiamHeader&           header,
                                                                  const AvpFrameMeta&         avp,
                                                                  yautils::allocators::Arena* arena) noexcept
{
    return yautils::Expected<ValueT, ErrorPtr>(
        yautils::makeUnexpected(InvalidAvpValueError::create(header, avpContextFromView(avp), ArenaPtr(arena))));
}

template <class ValueT>
[[nodiscard]] yautils::Expected<ValueT, ErrorPtr> avpValueOutOfMemory(const DiamHeader&           header,
                                                                      const AvpFrameMeta&         avp,
                                                                      yautils::allocators::Arena* arena) noexcept
{
    return yautils::Expected<ValueT, ErrorPtr>(
        yautils::makeUnexpected(OutOfMemoryError::create(header, avp.value().size(), ArenaPtr(arena))));
}

template <class ValueT>
struct AvpValueDecoder;

template <>
struct AvpValueDecoder<Unsigned32>
{
    [[nodiscard]] static yautils::Expected<Unsigned32, ErrorPtr> decode(const DiamHeader&           header,
                                                                        const AvpFrameMeta&         avp,
                                                                        yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Unsigned32>(header, avp, arena);
        }
        return loadBigEndian<std::uint32_t>(avp.value());
    }
};

template <>
struct AvpValueDecoder<Unsigned64>
{
    [[nodiscard]] static yautils::Expected<Unsigned64, ErrorPtr> decode(const DiamHeader&           header,
                                                                        const AvpFrameMeta&         avp,
                                                                        yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Unsigned64>(header, avp, arena);
        }
        return loadBigEndian<std::uint64_t>(avp.value());
    }
};

template <>
struct AvpValueDecoder<Integer32>
{
    [[nodiscard]] static yautils::Expected<Integer32, ErrorPtr> decode(const DiamHeader&           header,
                                                                       const AvpFrameMeta&         avp,
                                                                       yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Integer32>(header, avp, arena);
        }
        return std::bit_cast<Integer32>(loadBigEndian<std::uint32_t>(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Integer64>
{
    [[nodiscard]] static yautils::Expected<Integer64, ErrorPtr> decode(const DiamHeader&           header,
                                                                       const AvpFrameMeta&         avp,
                                                                       yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Integer64>(header, avp, arena);
        }
        return std::bit_cast<Integer64>(loadBigEndian<std::uint64_t>(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Float32>
{
    [[nodiscard]] static yautils::Expected<Float32, ErrorPtr> decode(const DiamHeader&           header,
                                                                     const AvpFrameMeta&         avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Float32>(header, avp, arena);
        }
        return std::bit_cast<Float32>(loadBigEndian<std::uint32_t>(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Float64>
{
    [[nodiscard]] static yautils::Expected<Float64, ErrorPtr> decode(const DiamHeader&           header,
                                                                     const AvpFrameMeta&         avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Float64>(header, avp, arena);
        }
        return std::bit_cast<Float64>(loadBigEndian<std::uint64_t>(avp.value()));
    }
};

template <StringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static yautils::Expected<ValueT, ErrorPtr> decode(const DiamHeader&           header,
                                                                    const AvpFrameMeta&         avp,
                                                                    yautils::allocators::Arena* arena) noexcept
    {
        const auto copied = copyToArena(arena, avp.value());
        if (not copied.has_value())
        {
            return avpValueOutOfMemory<ValueT>(header, avp, arena);
        }
        if (copied->empty())
        {
            return ValueT {};
        }
        return ValueT {std::string_view(reinterpret_cast<const char*>(copied->data()), copied->size())};
    }
};

template <OctetStringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static yautils::Expected<ValueT, ErrorPtr> decode(const DiamHeader&           header,
                                                                    const AvpFrameMeta&         avp,
                                                                    yautils::allocators::Arena* arena) noexcept
    {
        const auto copied = copyToArena(arena, avp.value());
        if (not copied.has_value())
        {
            return avpValueOutOfMemory<ValueT>(header, avp, arena);
        }
        return ValueT {*copied};
    }
};

template <>
struct AvpValueDecoder<Address>
{
    [[nodiscard]] static yautils::Expected<Address, ErrorPtr> decode(const DiamHeader&           header,
                                                                     const AvpFrameMeta&         avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() < 2)
        {
            return invalidAvpValue<Address>(header, avp, arena);
        }
        const auto familyValue = static_cast<std::uint16_t>(loadBigEndian<std::uint16_t>(avp.value().first(2)));
        if ((familyValue == 1 and avp.value().size() != 6) or (familyValue == 2 and avp.value().size() != 18))
        {
            return invalidAvpValue<Address>(header, avp, arena);
        }
        const auto copied = copyToArena(arena, avp.value().subspan(2));
        if (not copied.has_value())
        {
            return avpValueOutOfMemory<Address>(header, avp, arena);
        }
        return Address {static_cast<AddressFamily>(familyValue), *copied};
    }
};

template <>
struct AvpValueDecoder<Time>
{
    [[nodiscard]] static yautils::Expected<Time, ErrorPtr> decode(const DiamHeader&           header,
                                                                  const AvpFrameMeta&         avp,
                                                                  yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Time>(header, avp, arena);
        }
        return Time {loadBigEndian<std::uint32_t>(avp.value())};
    }
};

template <class ValueT>
requires std::is_enum_v<ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static yautils::Expected<ValueT, ErrorPtr> decode(const DiamHeader&           header,
                                                                    const AvpFrameMeta&         avp,
                                                                    yautils::allocators::Arena* arena) noexcept
    {
        using UnderlyingType = std::underlying_type_t<ValueT>;
        static_assert(sizeof(UnderlyingType) == 4);
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<ValueT>(header, avp, arena);
        }
        if constexpr (std::is_signed_v<UnderlyingType>)
        {
            return static_cast<ValueT>(std::bit_cast<std::int32_t>(loadBigEndian<std::uint32_t>(avp.value())));
        }
        else
        {
            return static_cast<ValueT>(loadBigEndian<std::uint32_t>(avp.value()));
        }
    }
};

template <class DataT>
[[nodiscard]] ErrorPtr decodeAvpFields(DataT&                      data,
                                       const DiamHeader&           header,
                                       std::span<const std::byte>  bytes,
                                       std::size_t                 dataOffset,
                                       yautils::allocators::Arena* arena) noexcept;

template <class AvpT>
struct AvpTargetDecoder
{
    [[nodiscard]] static ErrorPtr decode(AvpT&                       target,
                                         const DiamHeader&           header,
                                         const AvpFrameMeta&         view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        auto decoded = decodeAvpValue<typename AvpT::ValueType>(header, view, arena);
        if (not decoded.hasValue())
        {
            return decoded.error();
        }
        if constexpr (requires { target.setArenaView(decoded.value()); })
        {
            target.setArenaView(decoded.value());
        }
        else
        {
            static_cast<void>(target.set(decoded.value()));
        }
        return {};
    }
};

template <class AvpT>
requires GroupedValue<typename AvpT::ValueType>
struct AvpTargetDecoder<AvpT>
{
    [[nodiscard]] static ErrorPtr decode(AvpT&                       target,
                                         const DiamHeader&           header,
                                         const AvpFrameMeta&         view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        using ValueType = AvpT::ValueType;
        bindArenaToField(target, arena);
        auto* data = target.operator->();
        if (data == nullptr)
        {
            return OutOfMemoryError::create(header, sizeof(ValueType), ArenaPtr(arena));
        }
        const auto valueOffset = view.offset() + view.length() - view.value().size();
        return decodeAvpFields(*data, header, view.value(), valueOffset, arena);
    }
};

template <class FieldT>
struct FieldDecoder;

template <class AvpT>
struct FieldDecoder<Required<AvpT>>
{
    [[nodiscard]] static ErrorPtr decode(Required<AvpT>&             field,
                                         const DiamHeader&           header,
                                         const AvpFrameMeta&         view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        return AvpTargetDecoder<AvpT>::decode(static_cast<AvpT&>(field), header, view, arena);
    }
};

template <class AvpT>
struct FieldDecoder<Optional<AvpT>>
{
    [[nodiscard]] static ErrorPtr decode(Optional<AvpT>&             field,
                                         const DiamHeader&           header,
                                         const AvpFrameMeta&         view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        auto error = AvpTargetDecoder<AvpT>::decode(static_cast<AvpT&>(field), header, view, arena);
        if (error)
        {
            return error;
        }
        markOptionalPresent(field);
        return {};
    }
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
struct FieldDecoder<Repeated<AvpT, minValue, maxValue>>
{
    [[nodiscard]] static ErrorPtr decode(Repeated<AvpT, minValue, maxValue>& field,
                                         const DiamHeader&                   header,
                                         const AvpFrameMeta&                 view,
                                         yautils::allocators::Arena*         arena) noexcept
    {
        if (field.size() >= maxValue)
        {
            return AvpOccursTooManyTimesError::create(header, avpContextFromView(view), maxValue, ArenaPtr(arena));
        }
        auto* slot = field.emplaceBack();
        if (slot == nullptr)
        {
            return OutOfMemoryError::create(header, sizeof(AvpT), ArenaPtr(arena));
        }
        return AvpTargetDecoder<AvpT>::decode(*slot, header, view, arena);
    }
};

template <class DataT, std::size_t index>
[[nodiscard]] ErrorPtr decodeAvpField(DataT&                           data,
                                      const DiamHeader&                header,
                                      const AvpFrameMeta&              view,
                                      yautils::allocators::Arena*      arena,
                                      typename AvpSchema<DataT>::Mask& seen) noexcept
{
    using FieldT = yautils::FieldType<index, DataT>;
    auto& field  = yautils::getField<index>(data);
    auto  error  = FieldDecoder<FieldT>::decode(field, header, view, arena);
    if (not error)
    {
        seen |= (std::uint64_t {1} << index);
    }
    return error;
}

// clang-format off
// One library-wide X-macro list for fast runtime dispatch. fieldCount <= 64 is imposed by
// AvpSchema::Mask (std::uint64_t) and YAUTILS_REFLECT_MAX_FIELDS=64; this list covers all valid indices.
#define FASTDIAM_FIELD_DISPATCH_CASES(M) \
    M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) M(15) \
    M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) M(25) M(26) M(27) M(28) M(29) M(30) M(31) \
    M(32) M(33) M(34) M(35) M(36) M(37) M(38) M(39) M(40) M(41) M(42) M(43) M(44) M(45) M(46) M(47) \
    M(48) M(49) M(50) M(51) M(52) M(53) M(54) M(55) M(56) M(57) M(58) M(59) M(60) M(61) M(62) M(63)

template <class DataT>
[[gnu::always_inline]] ErrorPtr dispatchFieldIndex(std::size_t index,
                                                   DataT& data,
                                                   const DiamHeader& header,
                                                   const AvpFrameMeta& avp,
                                                   yautils::allocators::Arena* arena,
                                                   typename AvpSchema<DataT>::Mask& seen) noexcept
{
    static_assert(AvpSchema<DataT>::fieldCount <= 64, "field dispatch supports at most 64 fields");
    switch (index)
    {
#define FASTDIAM_FIELD_DISPATCH_CASE(N) \
    case N: \
        if constexpr ((N) < AvpSchema<DataT>::fieldCount) \
            return decodeAvpField<DataT, N>(data, header, avp, arena, seen); \
        break;
        FASTDIAM_FIELD_DISPATCH_CASES(FASTDIAM_FIELD_DISPATCH_CASE)
#undef FASTDIAM_FIELD_DISPATCH_CASE
    default: break;
    }
    std::terminate();
}

#undef FASTDIAM_FIELD_DISPATCH_CASES
// clang-format on

template <class FieldT>
[[nodiscard]] ErrorPtr repeatedMinimumError(const FieldT&               field,
                                            const DiamHeader&           header,
                                            yautils::allocators::Arena* arena) noexcept
{
    if constexpr (FieldT::isRepeated)
    {
        if (field.size() < FieldT::minCount)
        {
            using AvpType = FieldT::AvpType;
            return AvpOccursTooFewTimesError::create(header,
                                                     AvpKey {AvpType::code, AvpType::vendor},
                                                     FieldT::minCount,
                                                     field.size(),
                                                     ArenaPtr(arena));
        }
    }
    return {};
}

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
template <class DataT>
struct AvpDecoder
{
    using Schema                            = AvpSchema<DataT>;
    static constexpr std::size_t fieldCount = Schema::fieldCount;

    [[nodiscard]] static ErrorPtr decode(DataT&                      data,
                                         const DiamHeader&           header,
                                         std::span<const std::byte>  bytes,
                                         std::size_t                 dataOffset,
                                         yautils::allocators::Arena* arena) noexcept
    {
        typename Schema::Mask seenMask {};
        std::size_t           offset = 0;
        while (offset < bytes.size())
        {
            auto avpResult = decodeAvpFrameMeta(header, bytes.subspan(offset), arena, dataOffset + offset);
            if (not avpResult.hasValue()) [[unlikely]]
            {
                return avpResult.error();
            }
            const auto& avp = avpResult.value();
            const auto  key = avpKey(avp.code(), avp.vendor());
            if (const auto* field = Schema::table.find(key))
            {
                if ((avp.flags() & field->flagsMask) != (field->flags & field->flagsMask)) [[unlikely]]
                {
                    return InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                }
                if (not field->isRepeated and (seenMask & (std::uint64_t {1} << field->index)) != 0) [[unlikely]]
                {
                    return AvpOccursTooManyTimesError::create(header, avpContextFromView(avp), 1U, ArenaPtr(arena));
                }
                auto error = dispatchFieldIndex(field->index, data, header, avp, arena, seenMask);
                if (error) [[unlikely]]
                {
                    return error;
                }
            }
            else if (avp.hasFlag(AvpFlag::Mandatory)) [[unlikely]]
            {
                return UnknownMandatoryAvpError::create(header, avpContextFromView(avp), ArenaPtr(arena));
            }
            offset += avp.paddedLength();
        }

        const auto missing = Schema::requiredMask & ~seenMask;
        if (missing != 0) [[unlikely]]
        {
            for (std::size_t index = 0; index < fieldCount; ++index)
            {
                if ((missing & (std::uint64_t {1} << index)) == 0)
                {
                    continue;
                }
                const auto& info = Schema::fields[index];
                const auto  key  = AvpKey {keyCode(info.key), keyVendor(info.key)};
                return MissingRequiredAvpError::create(header, key, ArenaPtr(arena));
            }
        }

        ErrorPtr repeatedError;
        auto     checkRepeated = [&repeatedError, &header, arena](const auto& field)
        {
            if (not repeatedError)
            {
                repeatedError = repeatedMinimumError(field, header, arena);
            }
        };
        yautils::forEachField(data, [&](auto&... fields) { (checkRepeated(fields), ...); });
        if (repeatedError) [[unlikely]]
        {
            return repeatedError;
        }
        return {};
    }
};
// NOLINTEND(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

template <class DataT>
[[nodiscard]] ErrorPtr decodeAvpFields(DataT&                      data,
                                       const DiamHeader&           header,
                                       std::span<const std::byte>  bytes,
                                       std::size_t                 dataOffset,
                                       yautils::allocators::Arena* arena) noexcept
{
    static_assert(GroupedValue<DataT>, "decodeAvpFields<DataT> requires an aggregate of diameter fields");
    return AvpDecoder<DataT>::decode(data, header, bytes, dataOffset, arena);
}
}  // namespace details

template <class ValueT>
[[nodiscard]] inline yautils::Expected<ValueT, ErrorPtr> decodeAvpValue(const DiamHeader&           header,
                                                                        const AvpFrameMeta&         avp,
                                                                        yautils::allocators::Arena* arena) noexcept
{
    return details::AvpValueDecoder<ValueT>::decode(header, avp, arena);
}
}  // namespace fastdiam

#endif
