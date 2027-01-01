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

#include <fastdiam/codec/avp.hpp>
#include <fastdiam/codec/bitMask.hpp>
#include <fastdiam/codec/decoder/avpFrameMeta.hpp>
#include <fastdiam/codec/decoder/avpSchema.hpp>
#include <fastdiam/codec/decoder/avpValueDecoder.hpp>
#include <fastdiam/codec/error.hpp>
#include <fastdiam/codec/message.hpp>
#include <fastdiam/codec/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
template <GroupedValue DataT>
void decodeAvpFields(DataT&                      data,
                     const DiamHeader&           header,
                     std::span<const std::byte>  bytes,
                     std::size_t                 dataOffset,
                     yautils::allocators::Arena* arena,
                     ErrorPtr&                   error) noexcept;

template <class AvpT>
struct AvpTargetDecoder
{
    static void decode(AvpT&                       target,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        // Fixed-underlying enums admit every underlying value, including 0 without an enumerator.
        // NOLINTNEXTLINE(bugprone-invalid-enum-default-initialization)
        typename AvpT::ValueType decoded {};
        if (auto valueError = AvpValueDecoder<typename AvpT::ValueType>::decode(header, view, arena, decoded))
            [[unlikely]]
        {
            if (not error)
            {
                error = std::move(valueError);
            }
            return;
        }
        if constexpr (requires { target.setArenaView(decoded); })
        {
            target.setArenaView(decoded);
        }
        else
        {
            static_cast<void>(target.set(decoded));
        }
        return;
    }
};

template <>
struct AvpTargetDecoder<RawAvp>
{
    static void decode(RawAvp&                     target,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        static_cast<void>(header);
        static_cast<void>(arena);
        static_cast<void>(error);
        target.avpCode  = view.getCode();
        target.vendorId = view.getVendor();
        target.avpFlags = view.getFlags();
        target.value    = view.value();
        return;
    }
};

template <class AvpT>
requires GroupedValue<typename AvpT::ValueType>
struct AvpTargetDecoder<AvpT>
{
    static void decode(AvpT&                       target,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        using ValueType = AvpT::ValueType;
        bindArenaToField(target, arena);
        auto* data = target.operator->();
        if (data == nullptr) [[unlikely]]
        {
            if (not error)
            {
                error = OutOfMemoryError::create(header, sizeof(ValueType), ArenaPtr(arena));
            }
            return;
        }
        const auto valueOffset = view.getOffset() + view.getLength() - view.value().size();
        return decodeAvpFields(*data, header, view.value(), valueOffset, arena, error);
    }
};

template <class FieldT>
struct FieldDecoder;

template <class AvpT>
struct FieldDecoder<Required<AvpT>>
{
    static void decode(Required<AvpT>&             field,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        return AvpTargetDecoder<AvpT>::decode(static_cast<AvpT&>(field), header, view, arena, error);
    }
};

template <class AvpT>
struct FieldDecoder<Optional<AvpT>>
{
    static void decode(Optional<AvpT>&             field,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        AvpTargetDecoder<AvpT>::decode(static_cast<AvpT&>(field), header, view, arena, error);
        markOptionalPresent(field);
    }
};

template <class AvpT, std::size_t min, std::size_t max>
struct FieldDecoder<Repeated<AvpT, min, max>>
{
    static void decode(Repeated<AvpT, min, max>&   field,
                       const DiamHeader&           header,
                       const AvpFrameMeta&         view,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        // Unlimited repeated has no runtime max check: generated max is size_t::max.
        if constexpr (max != std::numeric_limits<std::size_t>::max())
        {
            if (field.size() >= max) [[unlikely]]
            {
                if (not error)
                {
                    error = AvpOccursTooManyTimesError::create(header, avpContextFromView(view), max, ArenaPtr(arena));
                }
                return;
            }
        }
        auto* slot = field.emplaceBack();
        if (slot == nullptr) [[unlikely]]
        {
            if (not error)
            {
                error = OutOfMemoryError::create(header, sizeof(AvpT), ArenaPtr(arena));
            }
            return;
        }
        return AvpTargetDecoder<AvpT>::decode(*slot, header, view, arena, error);
    }
};

template <class DataT, std::size_t index>
void decodeAvpField(DataT&                           data,
                    const DiamHeader&                header,
                    const AvpFrameMeta&              view,
                    yautils::allocators::Arena*      arena,
                    typename AvpSchema<DataT>::Mask& seen,
                    ErrorPtr&                        error) noexcept
{
    using FieldT = yautils::FieldType<index, DataT>;
    auto& field  = yautils::getField<index>(data);
    FieldDecoder<FieldT>::decode(field, header, view, arena, error);
    seen.set(index);
}

// clang-format off
// One library-wide X-macro list for fast runtime dispatch. AvpSchema::Mask covers up to
// 128 fields and YAUTILS_REFLECT_MAX_FIELDS is 128; this list covers all valid indices.
#define FASTDIAM_FIELD_DISPATCH_CASES(M) \
    M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) M(15) \
    M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) M(25) M(26) M(27) M(28) M(29) M(30) M(31) \
    M(32) M(33) M(34) M(35) M(36) M(37) M(38) M(39) M(40) M(41) M(42) M(43) M(44) M(45) M(46) M(47) \
    M(48) M(49) M(50) M(51) M(52) M(53) M(54) M(55) M(56) M(57) M(58) M(59) M(60) M(61) M(62) M(63) \
    M(64) M(65) M(66) M(67) M(68) M(69) M(70) M(71) M(72) M(73) M(74) M(75) M(76) M(77) M(78) M(79) \
    M(80) M(81) M(82) M(83) M(84) M(85) M(86) M(87) M(88) M(89) M(90) M(91) M(92) M(93) M(94) M(95) \
    M(96) M(97) M(98) M(99) M(100) M(101) M(102) M(103) M(104) M(105) M(106) M(107) M(108) M(109) M(110) M(111) \
    M(112) M(113) M(114) M(115) M(116) M(117) M(118) M(119) M(120) M(121) M(122) M(123) M(124) M(125) M(126) M(127)

template <GroupedValue DataT>
[[gnu::always_inline]] inline void dispatchFieldIndex(std::size_t index,
                                                 DataT& data,
                                                 const DiamHeader& header,
                                                 const AvpFrameMeta& avp,
                                                 yautils::allocators::Arena* arena,
                                                 typename AvpSchema<DataT>::Mask& seen,
                                                 ErrorPtr& error) noexcept
{
    switch (index)
    {
#define FASTDIAM_FIELD_DISPATCH_CASE(N) \
    case N: \
        if constexpr ((N) < AvpSchema<DataT>::fieldCount) \
            return decodeAvpField<DataT, N>(data, header, avp, arena, seen, error); \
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

    static void handleAvp(DataT&                      data,
                          const DiamHeader&           header,
                          const AvpFrameMeta&         avp,
                          AvpFieldLookup              field,
                          yautils::allocators::Arena* arena,
                          typename Schema::Mask&      seenMask,
                          ErrorPtr&                   error) noexcept
    {
        if (field.index != 0xFFU) [[likely]]
        {
            if ((avp.getFlags() & field.flagsMask) != (field.flags & field.flagsMask)) [[unlikely]]
            {
                if (not error)
                {
                    error = InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                }
                return;
            }
            if (not field.isRepeated and seenMask.test(field.index)) [[unlikely]]
            {
                if (not error)
                {
                    error = AvpOccursTooManyTimesError::create(header, avpContextFromView(avp), 1U, ArenaPtr(arena));
                }
                return;
            }
            dispatchFieldIndex(field.index, data, header, avp, arena, seenMask, error);
            return;
        }
        if (avp.hasFlag(AvpFlag::Mandatory)) [[unlikely]]
        {
            if (not error)
            {
                error = UnknownMandatoryAvpError::create(header, avpContextFromView(avp), ArenaPtr(arena));
            }
            return;
        }
        if constexpr (Schema::hasWildcard)
        {
            dispatchFieldIndex(Schema::wildcardIndex, data, header, avp, arena, seenMask, error);
        }
    }

    static void finalize(DataT&                      data,
                         const DiamHeader&           header,
                         yautils::allocators::Arena* arena,
                         typename Schema::Mask       seenMask,
                         ErrorPtr&                   error) noexcept
    {
        if (error) [[unlikely]]
        {
            return;
        }

        const auto missing = Schema::requiredMask & ~seenMask;
        if (missing.any()) [[unlikely]]
        {
            for (std::size_t index = 0; index < fieldCount; ++index)
            {
                if (not missing.test(index))
                {
                    continue;
                }
                const auto& info = Schema::fields[index];
                const auto  key  = AvpKey {keyCode(info.key), keyVendor(info.key)};
                error            = MissingRequiredAvpError::create(header, key, ArenaPtr(arena));
                return;
            }
        }

        auto checkRepeated = [&error, &header, arena](const auto& field)
        {
            if (not error)
            {
                error = repeatedMinimumError(field, header, arena);
            }
        };
        yautils::forEachField(data, [&](auto&... fields) { (checkRepeated(fields), ...); });
    }

    static void decode(DataT&                      data,
                       const DiamHeader&           header,
                       std::span<const std::byte>  bytes,
                       std::size_t                 dataOffset,
                       yautils::allocators::Arena* arena,
                       ErrorPtr&                   error) noexcept
    {
        typename Schema::Mask seenMask {};
        std::size_t           offset = 0;

        constexpr std::size_t scanCapacity = fieldCount == 0 ? 1 : fieldCount;
        auto* const scanned = bytes.empty()
                                  ? nullptr
                                  : static_cast<ScannedAvp*>(static_cast<void*>(
                                        arena->allocate(scanCapacity * sizeof(ScannedAvp), alignof(ScannedAvp))));
        if (not bytes.empty() and scanned == nullptr) [[unlikely]]
        {
            if (not error)
            {
                error = OutOfMemoryError::create(header, scanCapacity * sizeof(ScannedAvp), ArenaPtr(arena));
            }
            return;
        }

        while (offset < bytes.size())
        {
            std::size_t count = 0;
            while (count < scanCapacity and offset < bytes.size())
            {
                const auto remaining = bytes.subspan(offset);
                if (remaining.size() < 8) [[unlikely]]
                {
                    if (not error)
                    {
                        error = invalidAvpLengthError(header, remaining, arena, dataOffset + offset, AvpKey {}, 0, 0);
                    }
                    return;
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
                    if (not error)
                    {
                        error =
                            invalidAvpLengthError(header, remaining, arena, dataOffset + offset, key, flags, avpLength);
                    }
                    return;
                }
                const auto paddedLength = avpPaddedLength(avpLength);
                if (paddedLength > remaining.size()) [[unlikely]]
                {
                    if (not error)
                    {
                        error =
                            invalidAvpLengthError(header, remaining, arena, dataOffset + offset, key, flags, avpLength);
                    }
                    return;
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
                    if (not error)
                    {
                        error = InvalidAvpFlagsError::create(header, avpContextFromView(avp), ArenaPtr(arena));
                    }
                    offset += paddedLength;
                    continue;
                }

                const auto* field       = Schema::table.find(avpKey(code, vendor));
                const auto  fieldLookup = field == nullptr ? AvpFieldLookup {0xFFU, 0, 0, false, false} : *field;

                if (fieldLookup.index != 0xFFU and fieldLookup.isGrouped)
                {
                    ::new(static_cast<void*>(scanned + count))
                        ScannedAvp {static_cast<std::uint32_t>(dataOffset + offset),
                                    static_cast<std::uint32_t>(offset + headerSize),
                                    code,
                                    vendor,
                                    avpLength,
                                    fieldLookup,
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
                    handleAvp(data, header, avp, fieldLookup, arena, seenMask, error);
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
                handleAvp(data, header, avp, entry.field, arena, seenMask, error);
            }
        }

        finalize(data, header, arena, seenMask, error);
    }
};
// NOLINTEND(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

template <GroupedValue DataT>
void decodeAvpFields(DataT&                      data,
                     const DiamHeader&           header,
                     std::span<const std::byte>  bytes,
                     std::size_t                 dataOffset,
                     yautils::allocators::Arena* arena,
                     ErrorPtr&                   error) noexcept
{
    return AvpDecoder<DataT>::decode(data, header, bytes, dataOffset, arena, error);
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
