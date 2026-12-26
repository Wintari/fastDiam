#ifndef FASTDIAM_CORE_BODY_DECODE_HPP
#define FASTDIAM_CORE_BODY_DECODE_HPP

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

#include <yautils/allocators/arena.hpp>
#include <yautils/expected.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/avpView.hpp>
#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/message.hpp>
#include <fastdiam/core/valueCodec.hpp>

namespace fastdiam
{
namespace details
{
// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access, cppcoreguidelines-pro-bounds-constant-array-index): indices are validated against compile-time field counts before use.
enum class FieldShape : std::uint8_t
{
    Required,
    Optional,
    Repeated,
};

template <class FieldT>
struct BodyFieldTraits;

template <class AvpT>
struct BodyFieldTraits<Required<AvpT>>
{
    using AvpType   = AvpT;
    using ValueType = AvpT::ValueType;

    static constexpr FieldShape  shape    = FieldShape::Required;
    static constexpr std::size_t minCount = 1;
    static constexpr std::size_t maxCount = 1;
};

template <class AvpT>
struct BodyFieldTraits<Optional<AvpT>>
{
    using AvpType   = AvpT;
    using ValueType = AvpT::ValueType;

    static constexpr FieldShape  shape    = FieldShape::Optional;
    static constexpr std::size_t minCount = 0;
    static constexpr std::size_t maxCount = 1;
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
struct BodyFieldTraits<Repeated<AvpT, minValue, maxValue>>
{
    using AvpType   = AvpT;
    using ValueType = AvpT::ValueType;

    static constexpr FieldShape  shape    = FieldShape::Repeated;
    static constexpr std::size_t minCount = minValue;
    static constexpr std::size_t maxCount = maxValue;
};

template <class BodyT, std::size_t index = 0>
[[nodiscard]] constexpr std::size_t findBodyFieldIndex(std::uint32_t code, std::uint32_t vendor) noexcept
{
    constexpr auto fieldCount = yautils::fieldsCount<BodyT>();
    if constexpr (index == fieldCount)
    {
        return fieldCount;
    }
    else
    {
        using FieldT  = yautils::FieldType<index, BodyT>;
        using AvpType = BodyFieldTraits<FieldT>::AvpType;
        if (code == AvpType::code and vendor == AvpType::vendor)
        {
            return index;
        }
        return findBodyFieldIndex<BodyT, index + 1>(code, vendor);
    }
}

template <class BodyT>
[[nodiscard]] DecodeError decodeBodyFields(BodyT&                      body,
                                           const DiamHeader&           header,
                                           std::span<const std::byte>  bodyBytes,
                                           std::size_t                 bodyOffset,
                                           yautils::allocators::Arena& arena) noexcept;

template <class BodyT>
[[nodiscard]] DecodeError scanBodyFieldCounts(
    BodyT&                                                  body,
    const DiamHeader&                                       header,
    std::span<const std::byte>                              bodyBytes,
    std::size_t                                             bodyOffset,
    std::array<std::size_t, yautils::fieldsCount<BodyT>()>& counts,
    std::array<AvpContext, yautils::fieldsCount<BodyT>()>&  lastContexts) noexcept
{
    (void)body;
    constexpr auto fieldCount = yautils::fieldsCount<BodyT>();
    std::size_t    offset     = 0;
    while (offset < bodyBytes.size())
    {
        auto avpResult = decodeAvp(header, bodyBytes.subspan(offset), bodyOffset + offset);
        if (not avpResult.hasValue())
        {
            return avpResult.error();
        }
        const auto& avp   = avpResult.value();
        const auto  index = findBodyFieldIndex<BodyT>(avp.code, avp.vendor);
        if (index == fieldCount)
        {
            if (avp.hasFlag(AvpFlag::Mandatory))
            {
                return makeDecodeError<UnknownMandatoryAvpError>(header, avpContextFromView(avp));
            }
        }
        else
        {
            ++counts[index];
            lastContexts[index] = avpContextFromView(avp);
        }
        offset += avp.paddedLength;
    }
    return {};
}

template <class BodyT, std::size_t index = 0>
[[nodiscard]] DecodeError validateBodyFieldCounts(
    const DiamHeader&                                             header,
    const std::array<std::size_t, yautils::fieldsCount<BodyT>()>& counts,
    const std::array<AvpContext, yautils::fieldsCount<BodyT>()>&  lastContexts) noexcept
{
    constexpr auto fieldCount = yautils::fieldsCount<BodyT>();
    if constexpr (index == fieldCount)
    {
        return {};
    }
    else
    {
        using FieldT  = yautils::FieldType<index, BodyT>;
        using Traits  = BodyFieldTraits<FieldT>;
        using AvpType = Traits::AvpType;
        constexpr AvpKey key {.code = AvpType::code, .vendor = AvpType::vendor};
        if (counts[index] > Traits::maxCount)
        {
            return makeDecodeError<AvpOccursTooManyTimesError>(header, lastContexts[index], Traits::maxCount);
        }
        if (counts[index] < Traits::minCount)
        {
            if constexpr (Traits::shape == FieldShape::Required)
            {
                return makeDecodeError<MissingRequiredAvpError>(header, key);
            }
            return makeDecodeError<AvpOccursTooFewTimesError>(header, key, Traits::minCount, counts[index]);
        }
        return validateBodyFieldCounts<BodyT, index + 1>(header, counts, lastContexts);
    }
}

template <class BodyT, std::size_t index = 0>
[[nodiscard]] DecodeError allocateRepeatedBodyFields(
    BodyT&                                                        body,
    const DiamHeader&                                             header,
    const std::array<std::size_t, yautils::fieldsCount<BodyT>()>& counts,
    yautils::allocators::Arena&                                   arena) noexcept
{
    constexpr auto fieldCount = yautils::fieldsCount<BodyT>();
    if constexpr (index == fieldCount)
    {
        return {};
    }
    else
    {
        using FieldT = yautils::FieldType<index, BodyT>;
        using Traits = BodyFieldTraits<FieldT>;
        if constexpr (Traits::shape == FieldShape::Repeated)
        {
            using AvpType = Traits::AvpType;
            auto& field   = yautils::getField<index>(body);
            if (counts[index] != 0)
            {
                auto* elements = arena.createArray<AvpType>(counts[index]);
                if (elements == nullptr)
                {
                    return makeDecodeError<OutOfMemoryError>(header, counts[index] * sizeof(AvpType));
                }
                field.value = std::span<AvpType> {elements, counts[index]};
            }
            field.arena = &arena;
        }
        return allocateRepeatedBodyFields<BodyT, index + 1>(body, header, counts, arena);
    }
}

template <class AvpT>
[[nodiscard]] DecodeError decodeBodyValue(const DiamHeader&           header,
                                          const AvpView&              view,
                                          yautils::allocators::Arena& arena,
                                          AvpT&                       target) noexcept
{
    using ValueType = AvpT::ValueType;
    if constexpr (GroupedValue<ValueType>)
    {
        auto* data = arena.create<ValueType>();
        if (data == nullptr)
        {
            return makeDecodeError<OutOfMemoryError>(header, sizeof(ValueType));
        }
        const auto valueOffset = view.offset + view.length - view.value.size();
        auto       error       = decodeBodyFields(*data, header, view.value, valueOffset, arena);
        if (error)
        {
            return error;
        }
        target.value = data;
    }
    else
    {
        auto decoded = decodeAvpValue<ValueType>(header, view, arena);
        if (not decoded.hasValue())
        {
            return decoded.error();
        }
        if constexpr (std::is_enum_v<ValueType>)
        {
            target.set(decoded.value());
        }
        else
        {
            target.value = decoded.value();
        }
    }
    if constexpr (requires { target.arena = &arena; })
    {
        // cppcheck-suppress redundantAssignment
        target.arena = &arena;
    }
    return {};
}

template <class BodyT, std::size_t index = 0>
[[nodiscard]] DecodeError assignBodyFieldOccurrence(BodyT&                      body,
                                                    std::size_t                 fieldIndex,
                                                    const DiamHeader&           header,
                                                    const AvpView&              view,
                                                    std::size_t                 occurrenceIndex,
                                                    yautils::allocators::Arena& arena) noexcept
{
    constexpr auto fieldCount = yautils::fieldsCount<BodyT>();
    if constexpr (index == fieldCount)
    {
        return {};
    }
    else if (fieldIndex == index)
    {
        using FieldT = yautils::FieldType<index, BodyT>;
        using Traits = BodyFieldTraits<FieldT>;
        auto& field  = yautils::getField<index>(body);
        if constexpr (Traits::shape == FieldShape::Repeated)
        {
            return decodeBodyValue(header, view, arena, field.value[occurrenceIndex]);
        }
        else
        {
            auto error = decodeBodyValue(header, view, arena, static_cast<Traits::AvpType&>(field));
            if (error)
            {
                return error;
            }
            if constexpr (Traits::shape == FieldShape::Optional)
            {
                field.present = true;
            }
            return {};
        }
    }
    else
    {
        return assignBodyFieldOccurrence<BodyT, index + 1>(body, fieldIndex, header, view, occurrenceIndex, arena);
    }
}

template <class BodyT>
[[nodiscard]] DecodeError fillBodyFields(BodyT&                      body,
                                         const DiamHeader&           header,
                                         std::span<const std::byte>  bodyBytes,
                                         std::size_t                 bodyOffset,
                                         yautils::allocators::Arena& arena) noexcept
{
    constexpr auto                      fieldCount = yautils::fieldsCount<BodyT>();
    std::array<std::size_t, fieldCount> occurrences {};
    std::size_t                         offset = 0;
    while (offset < bodyBytes.size())
    {
        auto avpResult = decodeAvp(header, bodyBytes.subspan(offset), bodyOffset + offset);
        if (not avpResult.hasValue())
        {
            return avpResult.error();
        }
        const auto& avp        = avpResult.value();
        const auto  fieldIndex = findBodyFieldIndex<BodyT>(avp.code, avp.vendor);
        if (fieldIndex != fieldCount)
        {
            auto error = assignBodyFieldOccurrence(body, fieldIndex, header, avp, occurrences[fieldIndex], arena);
            if (error)
            {
                return error;
            }
            ++occurrences[fieldIndex];
        }
        offset += avp.paddedLength;
    }
    return {};
}

template <class BodyT>
[[nodiscard]] DecodeError decodeBodyFields(BodyT&                      body,
                                           const DiamHeader&           header,
                                           std::span<const std::byte>  bodyBytes,
                                           std::size_t                 bodyOffset,
                                           yautils::allocators::Arena& arena) noexcept
{
    static_assert(GroupedValue<BodyT>, "BodyT must be an aggregate of Diameter fields");
    constexpr auto                      fieldCount = yautils::fieldsCount<BodyT>();
    std::array<std::size_t, fieldCount> counts {};
    std::array<AvpContext, fieldCount>  lastContexts {};

    auto error = scanBodyFieldCounts(body, header, bodyBytes, bodyOffset, counts, lastContexts);
    if (error)
    {
        return error;
    }
    error = validateBodyFieldCounts<BodyT>(header, counts, lastContexts);
    if (error)
    {
        return error;
    }
    error = allocateRepeatedBodyFields<BodyT>(body, header, counts, arena);
    if (error)
    {
        return error;
    }
    return fillBodyFields(body, header, bodyBytes, bodyOffset, arena);
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access, cppcoreguidelines-pro-bounds-constant-array-index)
}  // namespace details

template <class TypedMessageT>
requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; }
[[nodiscard]] yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError> decodeTypedMessage(
    std::span<const std::byte> message) noexcept
{
    auto headerResult = decodeDiamHeader(message);
    if (not headerResult.hasValue())
    {
        return yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError>(
            yautils::makeUnexpected(headerResult.error()));
    }

    const auto& header = headerResult.value();
    if (not MessageInfo<TypedMessageT>::matches(header))
    {
        return yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError>(
            yautils::makeUnexpected(details::makeDecodeError<UnknownMessageTypeError>(header)));
    }

    auto arena = yautils::allocators::makeArena();
    if (not arena)
    {
        return yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError>(
            yautils::makeUnexpected(details::makeDecodeError<OutOfMemoryError>(header, sizeof(TypedMessageT))));
    }

    auto messageResult = yautils::intrusive::make<TypedMessageT>(header, arena);
    if (not messageResult)
    {
        return yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError>(
            yautils::makeUnexpected(details::makeDecodeError<OutOfMemoryError>(header, sizeof(TypedMessageT))));
    }

    auto error = details::decodeBodyFields(static_cast<MessageInfo<TypedMessageT>::DataType&>(*messageResult),
                                           header,
                                           message.subspan(diamHeaderSize),
                                           diamHeaderSize,
                                           *messageResult->arena);
    if (error)
    {
        return yautils::Expected<yautils::intrusive::Ptr<TypedMessageT>, DecodeError>(yautils::makeUnexpected(error));
    }
    return messageResult;
}
}  // namespace fastdiam

#endif
