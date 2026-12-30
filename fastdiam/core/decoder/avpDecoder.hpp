#ifndef FASTDIAM_CORE_DECODER_AVPDECODER_HPP
#define FASTDIAM_CORE_DECODER_AVPDECODER_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include <yautils/expected.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/bitMask.hpp>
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

[[nodiscard, gnu::noinline]] ErrorPtr invalidAvpValue(const DiamHeader&           header,
                                                      const AvpFrameMeta&         avp,
                                                      yautils::allocators::Arena* arena) noexcept
{
    return InvalidAvpValueError::create(header, avpContextFromView(avp), ArenaPtr(arena));
}

[[nodiscard, gnu::noinline]] ErrorPtr avpValueOutOfMemory(const DiamHeader&           header,
                                                          const AvpFrameMeta&         avp,
                                                          yautils::allocators::Arena* arena) noexcept
{
    return OutOfMemoryError::create(header, avp.value().size(), ArenaPtr(arena));
}

template <class ValueT>
struct AvpValueDecoder;

template <>
struct AvpValueDecoder<Unsigned32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Unsigned32&                 out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = loadBigEndian<std::uint32_t>(avp.value());
        return {};
    }
};

template <>
struct AvpValueDecoder<Unsigned64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Unsigned64&                 out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = loadBigEndian<std::uint64_t>(avp.value());
        return {};
    }
};

template <class EnumT>
struct AvpValueDecoder<BitMask<EnumT>>
{
    using Underlying = typename BitMask<EnumT>::Underlying;

    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         BitMask<EnumT>&             out) noexcept
    {
        if (avp.value().size() != sizeof(Underlying)) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        if constexpr (sizeof(Underlying) == 4)
        {
            out.set(loadBigEndian<std::uint32_t>(avp.value()));
        }
        else
        {
            out.set(loadBigEndian<std::uint64_t>(avp.value()));
        }
        return {};
    }
};

template <>
struct AvpValueDecoder<Integer32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Integer32&                  out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Integer32>(loadBigEndian<std::uint32_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Integer64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Integer64&                  out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Integer64>(loadBigEndian<std::uint64_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Float32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Float32&                    out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Float32>(loadBigEndian<std::uint32_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Float64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Float64&                    out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Float64>(loadBigEndian<std::uint64_t>(avp.value()));
        return {};
    }
};

template <StringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        const auto value = avp.value();
        if (value.empty())
        {
            out = ValueT {};
            return {};
        }
        out = ValueT {std::string_view(reinterpret_cast<const char*>(value.data()), value.size())};
        return {};
    }
};

template <OctetStringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        out = ValueT {avp.value()};
        return {};
    }
};

template <>
struct AvpValueDecoder<Address>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Address&                    out) noexcept
    {
        if (avp.value().size() < 2) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        const auto familyValue = static_cast<std::uint16_t>(loadBigEndian<std::uint16_t>(avp.value().first(2)));
        if ((familyValue == 1 and avp.value().size() != 6) or (familyValue == 2 and avp.value().size() != 18))
            [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = Address {static_cast<AddressFamily>(familyValue), avp.value().subspan(2)};
        return {};
    }
};

template <>
struct AvpValueDecoder<Time>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Time&                       out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = Time {loadBigEndian<std::uint32_t>(avp.value())};
        return {};
    }
};

template <class ValueT>
requires std::is_enum_v<ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        using UnderlyingType = std::underlying_type_t<ValueT>;
        static_assert(sizeof(UnderlyingType) == 4);
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        if constexpr (std::is_signed_v<UnderlyingType>)
        {
            out = static_cast<ValueT>(std::bit_cast<std::int32_t>(loadBigEndian<std::uint32_t>(avp.value())));
        }
        else
        {
            out = static_cast<ValueT>(loadBigEndian<std::uint32_t>(avp.value()));
        }
        return {};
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
        // Fixed-underlying enums admit every underlying value, including 0 without an enumerator.
        // NOLINTNEXTLINE(bugprone-invalid-enum-default-initialization)
        typename AvpT::ValueType decoded {};
        if (auto error = AvpValueDecoder<typename AvpT::ValueType>::decode(header, view, arena, decoded)) [[unlikely]]
        {
            return error;
        }
        if constexpr (requires { target.setArenaView(decoded); })
        {
            target.setArenaView(decoded);
        }
        else
        {
            static_cast<void>(target.set(decoded));
        }
        return {};
    }
};

template <>
struct AvpTargetDecoder<RawAvp>
{
    [[nodiscard]] static ErrorPtr decode(RawAvp&                     target,
                                         const DiamHeader&           header,
                                         const AvpFrameMeta&         view,
                                         yautils::allocators::Arena* arena) noexcept
    {
        static_cast<void>(header);
        static_cast<void>(arena);
        target.avpCode    = view.code();
        target.vendorId   = view.vendor();
        target.flagsValue = view.flags();
        target.value      = view.value();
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
        if (data == nullptr) [[unlikely]]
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
        if (error) [[unlikely]]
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
        // Unlimited repeated has no runtime max check: generated max is size_t::max.
        if constexpr (maxValue != std::numeric_limits<std::size_t>::max())
        {
            if (field.size() >= maxValue) [[unlikely]]
            {
                return AvpOccursTooManyTimesError::create(header, avpContextFromView(view), maxValue, ArenaPtr(arena));
            }
        }
        auto* slot = field.emplaceBack();
        if (slot == nullptr) [[unlikely]]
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
[[gnu::always_inline]] inline ErrorPtr dispatchFieldIndex(std::size_t index,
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
        if (field.size() < FieldT::minCount) [[unlikely]]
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
struct ScannedAvp
{
    std::uint32_t  offset;
    std::uint32_t  valueOffset;
    std::uint32_t  code;
    std::uint32_t  vendor;
    std::uint32_t  length;
    AvpFieldLookup field;
    std::uint8_t   flags;
};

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
        ErrorPtr              error;

        constexpr std::size_t scanCapacity = fieldCount == 0 ? 1 : fieldCount;
        auto* const scanned = bytes.empty()
                                  ? nullptr
                                  : static_cast<ScannedAvp*>(static_cast<void*>(
                                        arena->allocate(scanCapacity * sizeof(ScannedAvp), alignof(ScannedAvp))));
        if (not bytes.empty() and scanned == nullptr) [[unlikely]]
        {
            return OutOfMemoryError::create(header, scanCapacity * sizeof(ScannedAvp), ArenaPtr(arena));
        }

        while (offset < bytes.size())
        {
            std::size_t count = 0;
            while (count < scanCapacity and offset < bytes.size())
            {
                const auto remaining = bytes.subspan(offset);
                if (remaining.size() < 8) [[unlikely]]
                {
                    error = error
                                ? error
                                : invalidAvpLengthError(header, remaining, arena, dataOffset + offset, AvpKey {}, 0, 0);
                    return error;
                }

                const auto    code      = loadBigEndian<std::uint32_t>(remaining.first(4));
                const auto    flags     = std::to_integer<std::uint8_t>(remaining.subspan(4, 1).front());
                const auto    avpLength = loadBigEndian<std::uint32_t>(remaining.subspan(5, 3));
                const bool    hasVendor = (flags & static_cast<std::uint8_t>(AvpFlag::Vendor)) != 0;
                std::uint32_t vendor    = 0;
                if (hasVendor and remaining.size() >= 12)
                {
                    vendor = loadBigEndian<std::uint32_t>(remaining.subspan(8, 4));
                }
                const auto key        = AvpKey {code, vendor};
                const auto headerSize = hasVendor ? 12U : 8U;
                if (avpLength < headerSize or avpLength > remaining.size()) [[unlikely]]
                {
                    error = error ? error
                                  : invalidAvpLengthError(header,
                                                          remaining,
                                                          arena,
                                                          dataOffset + offset,
                                                          key,
                                                          flags,
                                                          avpLength);
                    return error;
                }
                const auto paddedLength = avpPaddedLength(avpLength);
                if (paddedLength > remaining.size()) [[unlikely]]
                {
                    error = error ? error
                                  : invalidAvpLengthError(header,
                                                          remaining,
                                                          arena,
                                                          dataOffset + offset,
                                                          key,
                                                          flags,
                                                          avpLength);
                    return error;
                }
                if (hasVendor and vendor == 0U) [[unlikely]]
                {
                    const auto avp = AvpFrameMeta {code,
                                                   vendor,
                                                   flags,
                                                   avpLength,
                                                   paddedLength,
                                                   bytes.subspan(offset + headerSize, avpLength - headerSize),
                                                   dataOffset + offset};
                    error =
                        error ? error : InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                    return error;
                }

                const auto* field      = Schema::table.find(avpKey(code, vendor));
                const auto  fieldValue = field == nullptr ? AvpFieldLookup {0xFFU, 0, 0, false, false} : *field;

                if (fieldValue.index != 0xFFU and fieldValue.isGrouped)
                {
                    ::new(static_cast<void*>(scanned + count))
                        ScannedAvp {static_cast<std::uint32_t>(dataOffset + offset),
                                    static_cast<std::uint32_t>(offset + headerSize),
                                    code,
                                    vendor,
                                    avpLength,
                                    fieldValue,
                                    flags};
                    ++count;
                }
                else
                {
                    const auto avp = AvpFrameMeta {code,
                                                   vendor,
                                                   flags,
                                                   avpLength,
                                                   paddedLength,
                                                   bytes.subspan(offset + headerSize, avpLength - headerSize),
                                                   dataOffset + offset};
                    if (fieldValue.index != 0xFFU) [[likely]]
                    {
                        if ((avp.flags() & fieldValue.flagsMask) != (fieldValue.flags & fieldValue.flagsMask))
                            [[unlikely]]
                        {
                            error =
                                error ? error
                                      : InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                            return error;
                        }
                        if (not fieldValue.isRepeated and (seenMask & (std::uint64_t {1} << fieldValue.index)) != 0)
                            [[unlikely]]
                        {
                            error = error ? error
                                          : AvpOccursTooManyTimesError::create(header,
                                                                               avpContextFromView(avp),
                                                                               1U,
                                                                               ArenaPtr(arena));
                            return error;
                        }
                        auto dispatchError = dispatchFieldIndex(fieldValue.index, data, header, avp, arena, seenMask);
                        if (dispatchError) [[unlikely]]
                        {
                            const bool isUnknownMandatory =
                                dispatchError->errorCode() == ErrorCode::UnknownMandatoryAvp;
                            if (not error)
                            {
                                error = std::move(dispatchError);
                            }
                            if (not isUnknownMandatory)
                            {
                                return error;
                            }
                        }
                    }
                    else if (avp.hasFlag(AvpFlag::Mandatory)) [[unlikely]]
                    {
                        if (not error)
                        {
                            error = UnknownMandatoryAvpError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                        }
                    }
                    else if constexpr (Schema::hasWildcard)
                    {
                        auto dispatchError =
                            dispatchFieldIndex(Schema::wildcardIndex, data, header, avp, arena, seenMask);
                        if (dispatchError) [[unlikely]]
                        {
                            const bool isUnknownMandatory =
                                dispatchError->errorCode() == ErrorCode::UnknownMandatoryAvp;
                            if (not error)
                            {
                                error = std::move(dispatchError);
                            }
                            if (not isUnknownMandatory)
                            {
                                return error;
                            }
                        }
                    }
                }
                offset += paddedLength;
            }

            for (std::size_t i = 0; i < count; ++i)
            {
                const auto& entry        = scanned[i];
                const auto  headerSize   = (entry.flags & static_cast<std::uint8_t>(AvpFlag::Vendor)) != 0 ? 12U : 8U;
                const auto  paddedLength = avpPaddedLength(entry.length);
                const auto  avp          = AvpFrameMeta {entry.code,
                                                         entry.vendor,
                                                         entry.flags,
                                                         entry.length,
                                                         paddedLength,
                                                         bytes.subspan(entry.valueOffset, entry.length - headerSize),
                                                         entry.offset};
                if (entry.field.index != 0xFFU) [[likely]]
                {
                    const auto& field = entry.field;
                    if ((avp.flags() & field.flagsMask) != (field.flags & field.flagsMask)) [[unlikely]]
                    {
                        error = error ? error
                                      : InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                        return error;
                    }
                    if (not field.isRepeated and (seenMask & (std::uint64_t {1} << field.index)) != 0) [[unlikely]]
                    {
                        error = error ? error
                                      : AvpOccursTooManyTimesError::create(header,
                                                                           avpContextFromView(avp),
                                                                           1U,
                                                                           ArenaPtr(arena));
                        return error;
                    }
                    auto dispatchError = dispatchFieldIndex(field.index, data, header, avp, arena, seenMask);
                    if (dispatchError) [[unlikely]]
                    {
                        const bool isUnknownMandatory = dispatchError->errorCode() == ErrorCode::UnknownMandatoryAvp;
                        if (not error)
                        {
                            error = std::move(dispatchError);
                        }
                        if (not isUnknownMandatory)
                        {
                            return error;
                        }
                    }
                }
                else if (avp.hasFlag(AvpFlag::Mandatory)) [[unlikely]]
                {
                    if (not error)
                    {
                        error = UnknownMandatoryAvpError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                    }
                }
                else if constexpr (Schema::hasWildcard)
                {
                    auto dispatchError = dispatchFieldIndex(Schema::wildcardIndex, data, header, avp, arena, seenMask);
                    if (dispatchError) [[unlikely]]
                    {
                        const bool isUnknownMandatory = dispatchError->errorCode() == ErrorCode::UnknownMandatoryAvp;
                        if (not error)
                        {
                            error = std::move(dispatchError);
                        }
                        if (not isUnknownMandatory)
                        {
                            return error;
                        }
                    }
                }
            }
        }

        if (error) [[unlikely]]
        {
            return error;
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
    // Fixed-underlying enums admit every underlying value, including 0 without an enumerator.
    // NOLINTNEXTLINE(bugprone-invalid-enum-default-initialization)
    ValueT value {};
    if (auto error = details::AvpValueDecoder<ValueT>::decode(header, avp, arena, value)) [[unlikely]]
    {
        return yautils::Expected<ValueT, ErrorPtr>(yautils::makeUnexpected(std::move(error)));
    }
    return value;
}
}  // namespace fastdiam

#endif
