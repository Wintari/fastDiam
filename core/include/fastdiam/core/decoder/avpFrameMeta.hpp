#ifndef FASTDIAM_CORE_DECODER_AVPFRAMEMETA_HPP
#define FASTDIAM_CORE_DECODER_AVPFRAMEMETA_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

#include <yautils/expected.hpp>

#include <fastdiam/core/error.hpp>

namespace fastdiam
{
enum class AvpFlag : std::uint8_t
{
    Vendor    = 0x80U,
    Mandatory = 0x40U,
    Protected = 0x20U,
};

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
        : codeValue(codeValue)
        , vendorValue(vendorValue)
        , flagsValue(flagsValue)
        , lengthValue(lengthValue)
        , paddedLengthValue(paddedLengthValue)
        , valueValue(valueValue)
        , offsetValue(offsetValue)
    {
    }

    [[nodiscard]] constexpr std::uint32_t              code() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::uint32_t              vendor() const noexcept { return vendorValue; }
    [[nodiscard]] constexpr std::uint8_t               flags() const noexcept { return flagsValue; }
    [[nodiscard]] constexpr std::uint32_t              length() const noexcept { return lengthValue; }
    [[nodiscard]] constexpr std::size_t                paddedLength() const noexcept { return paddedLengthValue; }
    [[nodiscard]] constexpr std::span<const std::byte> value() const noexcept { return valueValue; }
    [[nodiscard]] constexpr std::size_t                offset() const noexcept { return offsetValue; }

    [[nodiscard]] constexpr bool hasFlag(AvpFlag flag) const noexcept
    {
        return (flagsValue & static_cast<std::uint8_t>(flag)) != 0;
    }

private:
    std::uint32_t              codeValue         = 0;
    std::uint32_t              vendorValue       = 0;
    std::uint8_t               flagsValue        = 0;
    std::uint32_t              lengthValue       = 0;
    std::size_t                paddedLengthValue = 0;
    std::span<const std::byte> valueValue;
    std::size_t                offsetValue = 0;
};

namespace details
{
template <std::unsigned_integral UIntT>
[[nodiscard]] constexpr UIntT swapBytes(UIntT value) noexcept
{
    static_assert(sizeof(UIntT) == 2 or sizeof(UIntT) == 4 or sizeof(UIntT) == 8);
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
    std::array<std::byte, sizeof(UIntT)> buffer {};
    std::ranges::copy(bytes, buffer.begin() + static_cast<std::ptrdiff_t>(sizeof(UIntT) - bytes.size()));
    auto value = std::bit_cast<UIntT>(buffer);
    if constexpr (std::endian::native == std::endian::little)
    {
        value = swapBytes(value);
    }
    return value;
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

[[nodiscard]] inline yautils::Expected<AvpFrameMeta, ErrorPtr> decodeAvpFrameMeta(const DiamHeader&           header,
                                                                                  std::span<const std::byte>  bytes,
                                                                                  yautils::allocators::Arena* arena,
                                                                                  std::size_t offset = 0)
{
    auto invalidLength = [&header, &arena, &bytes, offset](AvpKey key, std::uint8_t flags, std::uint32_t declaredLength)
    {
        return yautils::Expected<AvpFrameMeta, ErrorPtr>(yautils::makeUnexpected(
            details::makeDecodeError<InvalidAvpLengthError>(arena,
                                                            header,
                                                            AvpContext {key,
                                                                        flags,
                                                                        declaredLength,
                                                                        static_cast<std::uint32_t>(offset),
                                                                        static_cast<std::uint32_t>(bytes.size())})));
    };

    if (bytes.size() < 8)
    {
        return invalidLength(AvpKey {}, 0, 0);
    }

    const auto code       = details::loadBigEndian<std::uint32_t>(bytes.first(4));
    const auto flags      = std::to_integer<std::uint8_t>(bytes.subspan(4, 1).front());
    const auto avpLength  = details::loadBigEndian<std::uint32_t>(bytes.subspan(5, 3));
    const auto key        = AvpKey {code, 0};
    const bool hasVendor  = (flags & static_cast<std::uint8_t>(AvpFlag::Vendor)) != 0;
    const auto headerSize = hasVendor ? 12U : 8U;
    if (avpLength < headerSize or avpLength > bytes.size())
    {
        return invalidLength(key, flags, avpLength);
    }

    const auto paddedLength = details::avpPaddedLength(avpLength);
    if (paddedLength > bytes.size())
    {
        return invalidLength(key, flags, avpLength);
    }

    std::uint32_t vendor = 0;
    if (hasVendor)
    {
        vendor = details::loadBigEndian<std::uint32_t>(bytes.subspan(8, 4));
    }

    return AvpFrameMeta {code,
                         vendor,
                         flags,
                         avpLength,
                         paddedLength,
                         bytes.subspan(headerSize, avpLength - headerSize),
                         offset};
}
}  // namespace fastdiam

#endif
