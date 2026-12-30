#ifndef FASTDIAM_CORE_DECODER_AVPFRAMEMETA_HPP
#define FASTDIAM_CORE_DECODER_AVPFRAMEMETA_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <numeric>
#include <span>
#include <utility>

#include <yautils/expected.hpp>

#include <fastdiam/core/error.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
template <std::unsigned_integral UIntT>
requires(sizeof(UIntT) == 2 or sizeof(UIntT) == 4 or sizeof(UIntT) == 8)
[[nodiscard]] constexpr UIntT swapBytes(UIntT value) noexcept
{
    if constexpr (sizeof(UIntT) == 2)
    {
        return static_cast<UIntT>(__builtin_bswap16(value));
    }
    else if constexpr (sizeof(UIntT) == 4)
    {
        return static_cast<UIntT>(__builtin_bswap32(value));
    }
    else
    {
        return static_cast<UIntT>(__builtin_bswap64(value));
    }
}

template <std::unsigned_integral UIntT>
[[nodiscard]] constexpr UIntT loadBigEndian(std::span<const std::byte> bytes) noexcept
{
    assert(bytes.size() <= sizeof(UIntT));
    if (bytes.size() == sizeof(UIntT))
    {
        // Full-size loads are the hot case: load the word directly, then byte-swap once.
        UIntT value {};
        std::memcpy(&value, bytes.data(), sizeof(UIntT));
        if constexpr (std::endian::native == std::endian::little)
        {
            value = swapBytes(value);
        }
        return value;
    }
    // Short loads (notably the 3-byte AVP length) beat ranges-copy-to-buffer-bitcast.
    return std::accumulate(bytes.begin(),
                           bytes.end(),
                           UIntT {},
                           [](UIntT value, std::byte byte) noexcept
                           { return static_cast<UIntT>((value * UIntT {256U}) + std::to_integer<UIntT>(byte)); });
}

template <std::unsigned_integral UIntT>
constexpr void storeBigEndian(std::span<std::byte> bytes, UIntT value) noexcept
{
    assert(bytes.size() <= sizeof(UIntT));
    if constexpr (std::endian::native == std::endian::little)
    {
        value = swapBytes(value);
    }
    const auto storage = std::bit_cast<std::array<std::byte, sizeof(UIntT)>>(value);
    std::ranges::copy(storage.begin() + static_cast<std::ptrdiff_t>(sizeof(UIntT) - bytes.size()),
                      storage.end(),
                      bytes.begin());
}

[[nodiscard]] constexpr std::size_t avpPaddedLength(std::size_t length) noexcept
{
    return (length + 3U) & ~std::size_t {3U};
}
}  // namespace details

class AvpFrameMeta
{
public:
    constexpr AvpFrameMeta() noexcept = default;
    constexpr AvpFrameMeta(std::uint32_t              codeValue,
                           std::uint32_t              vendorValue,
                           std::uint8_t               flagsValue,
                           std::uint32_t              lengthValue,
                           std::size_t                paddedLengthValue,
                           std::span<const std::byte> valueValue,
                           std::size_t                offsetValue) noexcept
        : valueValue(valueValue)
        , paddedLengthValue(paddedLengthValue)
        , offsetValue(offsetValue)
        , codeValue(codeValue)
        , vendorValue(vendorValue)
        , lengthValue(lengthValue)
        , flagsValue(flagsValue)
    {
    }

    [[nodiscard]] constexpr std::uint32_t              getCode() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::uint32_t              getVendor() const noexcept { return vendorValue; }
    [[nodiscard]] constexpr std::uint8_t               getFlags() const noexcept { return flagsValue; }
    [[nodiscard]] constexpr std::uint32_t              getLength() const noexcept { return lengthValue; }
    [[nodiscard]] constexpr std::size_t                getPaddedLength() const noexcept { return paddedLengthValue; }
    [[nodiscard]] constexpr std::span<const std::byte> value() const noexcept { return valueValue; }
    [[nodiscard]] constexpr std::size_t                getOffset() const noexcept { return offsetValue; }

    [[nodiscard]] constexpr bool hasFlag(AvpFlag flag) const noexcept
    {
        return (flagsValue & static_cast<std::uint8_t>(flag)) != 0;
    }

private:
    std::span<const std::byte> valueValue;
    std::size_t                paddedLengthValue = 0;
    std::size_t                offsetValue       = 0;
    std::uint32_t              codeValue         = 0;
    std::uint32_t              vendorValue       = 0;
    std::uint32_t              lengthValue       = 0;
    std::uint8_t               flagsValue        = 0;
};

[[nodiscard]] inline AvpContext avpContextFromView(const AvpFrameMeta& avp) noexcept
{
    return AvpContext {
        AvpKey {avp.getCode(), avp.getVendor()},
        avp.getFlags(),
        avp.getLength(),
        static_cast<std::uint32_t>(avp.getOffset()),
        avp.getLength()
    };
}

// Cold error construction must not inflate the per-AVP header parser.
[[nodiscard, gnu::noinline]] inline ErrorPtr invalidAvpLengthError(const DiamHeader&           header,
                                                                   std::span<const std::byte>  bytes,
                                                                   yautils::allocators::Arena* arena,
                                                                   std::size_t                 offset,
                                                                   AvpKey                      key,
                                                                   std::uint8_t                flags,
                                                                   std::uint32_t               declaredLength) noexcept
{
    return InvalidAvpLengthError::create(header,
                                         AvpContext {key,
                                                     flags,
                                                     declaredLength,
                                                     static_cast<std::uint32_t>(offset),
                                                     static_cast<std::uint32_t>(bytes.size())},
                                         ArenaPtr(arena));
}

// g++10 stops inlining this per-AVP parser without the explicit attribute (measured ~25% decode).
// ErrorPtr return keeps Expected/variant construction off the per-AVP path.
[[nodiscard, gnu::always_inline]] inline ErrorPtr decodeAvpFrameMetaInto(const DiamHeader&           header,
                                                                         std::span<const std::byte>  bytes,
                                                                         yautils::allocators::Arena* arena,
                                                                         AvpFrameMeta&               out,
                                                                         std::size_t offset = 0) noexcept
{
    if (bytes.size() < 8) [[unlikely]]
    {
        return invalidAvpLengthError(header, bytes, arena, offset, AvpKey {}, 0, 0);
    }

    const auto    code      = details::loadBigEndian<std::uint32_t>(bytes.first(4));
    const auto    flags     = std::to_integer<std::uint8_t>(bytes.subspan(4, 1).front());
    const auto    avpLength = details::loadBigEndian<std::uint32_t>(bytes.subspan(5, 3));
    const bool    hasVendor = (flags & static_cast<std::uint8_t>(AvpFlag::Vendor)) != 0;
    std::uint32_t vendor    = 0;
    if (hasVendor and bytes.size() >= 12)
    {
        vendor = details::loadBigEndian<std::uint32_t>(bytes.subspan(8, 4));
    }
    const auto key        = AvpKey {code, vendor};
    const auto headerSize = hasVendor ? 12U : 8U;
    if (avpLength < headerSize or avpLength > bytes.size()) [[unlikely]]
    {
        return invalidAvpLengthError(header, bytes, arena, offset, key, flags, avpLength);
    }

    const auto paddedLength = details::avpPaddedLength(avpLength);
    if (paddedLength > bytes.size()) [[unlikely]]
    {
        return invalidAvpLengthError(header, bytes, arena, offset, key, flags, avpLength);
    }

    out = AvpFrameMeta {code,
                        vendor,
                        flags,
                        avpLength,
                        paddedLength,
                        bytes.subspan(headerSize, avpLength - headerSize),
                        offset};
    return {};
}

[[nodiscard]] inline yautils::Expected<AvpFrameMeta, ErrorPtr> decodeAvpFrameMeta(const DiamHeader&           header,
                                                                                  std::span<const std::byte>  bytes,
                                                                                  yautils::allocators::Arena* arena,
                                                                                  std::size_t offset = 0)
{
    AvpFrameMeta result {};
    if (auto error = decodeAvpFrameMetaInto(header, bytes, arena, result, offset)) [[unlikely]]
    {
        return yautils::Expected<AvpFrameMeta, ErrorPtr>(yautils::makeUnexpected(std::move(error)));
    }
    return result;
}
}  // namespace fastdiam

#endif
