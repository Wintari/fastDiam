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
#include <fastdiam/core/decoder/avpFrame.hpp>
#include <fastdiam/core/decoder/avpSchema.hpp>
#include <fastdiam/core/decoder/envelope.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/message.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
[[nodiscard]] inline AvpContext avpContextFromView(const AvpView& avp) noexcept
{
    return AvpContext {
        AvpKey {avp.code(), avp.vendor()},
        avp.flags(),
        avp.length(),
        static_cast<std::uint32_t>(avp.offset()),
        static_cast<std::uint32_t>(avp.value().size())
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

[[nodiscard]] inline std::optional<std::span<const std::byte>> copyToArena(yautils::allocators::Arena* arena,
                                                                           std::span<const std::byte>  bytes) noexcept
{
    if (bytes.empty())
    {
        return std::span<const std::byte> {};
    }
    auto* target = arena->allocate(bytes.size(), alignof(std::byte));
    if (target == nullptr)
    {
        return std::nullopt;
    }
    std::ranges::copy(bytes, target);
    return std::span<const std::byte> {target, bytes.size()};
}

template <class ValueT>
[[nodiscard]] yautils::Expected<ValueT, ErrorPtr> invalidAvpValue(const DiamHeader&           header,
                                                                  const AvpView&              avp,
                                                                  yautils::allocators::Arena* arena) noexcept
{
    return yautils::Expected<ValueT, ErrorPtr>(
        yautils::makeUnexpected(makeDecodeError<InvalidAvpValueError>(arena, header, avpContextFromView(avp))));
}

template <class ValueT>
[[nodiscard]] yautils::Expected<ValueT, ErrorPtr> avpValueOutOfMemory(const DiamHeader&           header,
                                                                      const AvpView&              avp,
                                                                      yautils::allocators::Arena* arena) noexcept
{
    return yautils::Expected<ValueT, ErrorPtr>(
        yautils::makeUnexpected(makeDecodeError<OutOfMemoryError>(arena, header, avp.value().size())));
}

template <class ValueT>
struct AvpValueDecoder;

template <>
struct AvpValueDecoder<Unsigned32>
{
    [[nodiscard]] static yautils::Expected<Unsigned32, ErrorPtr> decode(const DiamHeader&           header,
                                                                        const AvpView&              avp,
                                                                        yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Unsigned32>(header, avp, arena);
        }
        return loadBigEndian(avp.value());
    }
};

template <>
struct AvpValueDecoder<Unsigned64>
{
    [[nodiscard]] static yautils::Expected<Unsigned64, ErrorPtr> decode(const DiamHeader&           header,
                                                                        const AvpView&              avp,
                                                                        yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Unsigned64>(header, avp, arena);
        }
        return loadBigEndian64(avp.value());
    }
};

template <>
struct AvpValueDecoder<Integer32>
{
    [[nodiscard]] static yautils::Expected<Integer32, ErrorPtr> decode(const DiamHeader&           header,
                                                                       const AvpView&              avp,
                                                                       yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Integer32>(header, avp, arena);
        }
        return std::bit_cast<Integer32>(loadBigEndian(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Integer64>
{
    [[nodiscard]] static yautils::Expected<Integer64, ErrorPtr> decode(const DiamHeader&           header,
                                                                       const AvpView&              avp,
                                                                       yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Integer64>(header, avp, arena);
        }
        return std::bit_cast<Integer64>(loadBigEndian64(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Float32>
{
    [[nodiscard]] static yautils::Expected<Float32, ErrorPtr> decode(const DiamHeader&           header,
                                                                     const AvpView&              avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Float32>(header, avp, arena);
        }
        return std::bit_cast<Float32>(loadBigEndian(avp.value()));
    }
};

template <>
struct AvpValueDecoder<Float64>
{
    [[nodiscard]] static yautils::Expected<Float64, ErrorPtr> decode(const DiamHeader&           header,
                                                                     const AvpView&              avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 8)
        {
            return invalidAvpValue<Float64>(header, avp, arena);
        }
        return std::bit_cast<Float64>(loadBigEndian64(avp.value()));
    }
};

template <StringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static yautils::Expected<ValueT, ErrorPtr> decode(const DiamHeader&           header,
                                                                    const AvpView&              avp,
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
                                                                    const AvpView&              avp,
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
                                                                     const AvpView&              avp,
                                                                     yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() < 2)
        {
            return invalidAvpValue<Address>(header, avp, arena);
        }
        const auto familyValue = static_cast<std::uint16_t>(loadBigEndian(avp.value().first(2)));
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
                                                                  const AvpView&              avp,
                                                                  yautils::allocators::Arena* arena) noexcept
    {
        if (avp.value().size() != 4)
        {
            return invalidAvpValue<Time>(header, avp, arena);
        }
        return Time {loadBigEndian(avp.value())};
    }
};

template <class ValueT>
requires std::is_enum_v<ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static yautils::Expected<ValueT, ErrorPtr> decode(const DiamHeader&           header,
                                                                    const AvpView&              avp,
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
            return static_cast<ValueT>(std::bit_cast<std::int32_t>(loadBigEndian(avp.value())));
        }
        else
        {
            return static_cast<ValueT>(loadBigEndian(avp.value()));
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
                                         const AvpView&              view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        auto decoded = decodeAvpValue<typename AvpT::ValueType>(header, view, arena);
        if (not decoded.hasValue())
        {
            return decoded.error();
        }
        target.set(decoded.value());
        return {};
    }
};

template <class AvpT>
requires GroupedValue<typename AvpT::ValueType>
struct AvpTargetDecoder<AvpT>
{
    [[nodiscard]] static ErrorPtr decode(AvpT&                       target,
                                         const DiamHeader&           header,
                                         const AvpView&              view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        using ValueType = AvpT::ValueType;
        bindArenaToField(target, arena);
        auto* data = target.operator->();
        if (data == nullptr)
        {
            return makeDecodeError<OutOfMemoryError>(arena, header, sizeof(ValueType));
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
                                         const AvpView&              view,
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
                                         const AvpView&              view,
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
                                         const AvpView&                      view,
                                         yautils::allocators::Arena*         arena) noexcept
    {
        auto* slot = field.emplaceBack();
        if (slot == nullptr)
        {
            return makeDecodeError<OutOfMemoryError>(arena, header, sizeof(AvpT));
        }
        return AvpTargetDecoder<AvpT>::decode(*slot, header, view, arena);
    }
};

template <class DataT>
using AvpFieldHandler = ErrorPtr (*)(DataT&, const DiamHeader&, const AvpView&, yautils::allocators::Arena*) noexcept;

template <class DataT, std::size_t index>
[[nodiscard]] ErrorPtr decodeAvpField(DataT&                      data,
                                      const DiamHeader&           header,
                                      const AvpView&              view,
                                      yautils::allocators::Arena* arena) noexcept
{
    using FieldT = yautils::FieldType<index, DataT>;
    auto& field  = yautils::getField<index>(data);
    return FieldDecoder<FieldT>::decode(field, header, view, arena);
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeFieldHandlers(std::index_sequence<indices...>) noexcept
{
    return std::array<AvpFieldHandler<DataT>, sizeof...(indices)> {&decodeAvpField<DataT, indices>...};
}

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
template <class DataT>
struct AvpDecoder
{
    using Schema                            = AvpSchema<DataT>;
    static constexpr std::size_t fieldCount = Schema::fieldCount;
    static constexpr auto        handlers   = makeFieldHandlers<DataT>(std::make_index_sequence<fieldCount> {});

    [[nodiscard]] static ErrorPtr decode(DataT&                      data,
                                         const DiamHeader&           header,
                                         std::span<const std::byte>  bytes,
                                         std::size_t                 dataOffset,
                                         yautils::allocators::Arena* arena) noexcept
    {
        std::array<std::size_t, fieldCount> counts {};
        typename Schema::Mask               seenMask;
        std::size_t                         offset = 0;
        while (offset < bytes.size())
        {
            auto avpResult = decodeAvp(header, bytes.subspan(offset), arena, dataOffset + offset);
            if (not avpResult.hasValue())
            {
                return avpResult.error();
            }
            const auto& avp     = avpResult.value();
            const auto  context = avpContextFromView(avp);
            const auto  key     = avpKey(avp.code(), avp.vendor());
            if (const auto* indexPtr = Schema::table.find(key))
            {
                const auto  index = *indexPtr;
                const auto& info  = Schema::fields[index];
                if (seenMask.test(index) and Schema::singleMask.test(index))
                {
                    return makeDecodeError<AvpOccursTooManyTimesError>(arena, header, context, info.maxCount);
                }
                ++counts[index];
                if (counts[index] > info.maxCount)
                {
                    return makeDecodeError<AvpOccursTooManyTimesError>(arena, header, context, info.maxCount);
                }
                seenMask.set(index);
                auto error = handlers[index](data, header, avp, arena);
                if (error)
                {
                    return error;
                }
            }
            else if (avp.hasFlag(AvpFlag::Mandatory))
            {
                return makeDecodeError<UnknownMandatoryAvpError>(arena, header, context);
            }
            offset += avp.paddedLength();
        }

        const auto missing = Schema::requiredMask & ~seenMask;
        if (missing.any())
        {
            for (std::size_t index = 0; index < fieldCount; ++index)
            {
                if (not missing.test(index))
                {
                    continue;
                }
                const auto& info = Schema::fields[index];
                const auto  key  = AvpKey {keyCode(info.key), keyVendor(info.key)};
                if (info.shape == FieldShape::Required)
                {
                    return makeDecodeError<MissingRequiredAvpError>(arena, header, key);
                }
                return makeDecodeError<AvpOccursTooFewTimesError>(arena, header, key, info.minCount, counts[index]);
            }
        }
        for (std::size_t index = 0; index < fieldCount; ++index)
        {
            const auto& info = Schema::fields[index];
            if (counts[index] < info.minCount)
            {
                const auto key = AvpKey {keyCode(info.key), keyVendor(info.key)};
                return makeDecodeError<AvpOccursTooFewTimesError>(arena, header, key, info.minCount, counts[index]);
            }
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
                                                                        const AvpView&              avp,
                                                                        yautils::allocators::Arena* arena) noexcept
{
    return details::AvpValueDecoder<ValueT>::decode(header, avp, arena);
}

template <class TypedMessageT>
requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; }
[[nodiscard]] yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr> decodeTypedMessage(
    std::span<const std::byte> message) noexcept
{
    auto arena = yautils::allocators::makeArena();
    if (not arena)
    {
        std::terminate();
    }

    auto* arenaPtr     = arena.get();
    auto  headerResult = decodeDiamHeader(message, arenaPtr);
    if (not headerResult.hasValue())
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(headerResult.error()));
    }

    const auto& header = headerResult.value();
    if (not MessageInfo<TypedMessageT>::matches(header))
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(
            yautils::makeUnexpected(details::makeDecodeError<UnknownMessageTypeError>(arenaPtr, header)));
    }

    auto messageResult = yautils::intrusive::make<TypedMessageT>(header, arena);
    if (not messageResult)
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(
            details::makeDecodeError<OutOfMemoryError>(arenaPtr, header, sizeof(TypedMessageT))));
    }

    auto error = details::decodeAvpFields(static_cast<MessageInfo<TypedMessageT>::DataType&>(*messageResult),
                                          header,
                                          message.subspan(diamHeaderSize),
                                          diamHeaderSize,
                                          arenaPtr);
    if (error)
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(error));
    }
    return messageResult;
}
}  // namespace fastdiam

#endif
