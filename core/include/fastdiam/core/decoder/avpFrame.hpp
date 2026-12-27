#ifndef FASTDIAM_CORE_DECODER_AVPFRAME_HPP
#define FASTDIAM_CORE_DECODER_AVPFRAME_HPP

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>

#include <yautils/expected.hpp>

#include <fastdiam/core/error.hpp>

namespace fastdiam
{
enum class AvpFlag : std::uint8_t
{
    Vendor    = 0x80U,
    Mandatory = 0x40U,
};

struct AvpView
{
    constexpr AvpView() noexcept = default;
    constexpr AvpView(std::uint32_t              codeValue,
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
[[nodiscard]] constexpr std::uint32_t loadBigEndian(std::span<const std::byte> bytes) noexcept
{
    return std::accumulate(bytes.begin(),
                           bytes.end(),
                           std::uint32_t {},
                           [](std::uint32_t value, std::byte byte)
                           { return (value << 8U) | std::to_integer<std::uint32_t>(byte); });
}

[[nodiscard]] constexpr std::size_t avpPaddedLength(std::size_t length) noexcept
{
    return (length + 3U) & ~std::size_t {3U};
}
}  // namespace details

[[nodiscard]] inline yautils::Expected<AvpView, ErrorPtr> parseAvpView(const DiamHeader&           header,
                                                                       std::span<const std::byte>  bytes,
                                                                       yautils::allocators::Arena* arena,
                                                                       std::size_t                 offset = 0)
{
    auto invalidLength = [&header, &arena, &bytes, offset](AvpKey key, std::uint8_t flags, std::uint32_t declaredLength)
    {
        return yautils::Expected<AvpView, ErrorPtr>(yautils::makeUnexpected(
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

    const auto code       = details::loadBigEndian(bytes.first(4));
    const auto flags      = std::to_integer<std::uint8_t>(bytes.subspan(4, 1).front());
    const auto avpLength  = details::loadBigEndian(bytes.subspan(5, 3));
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
        vendor = details::loadBigEndian(bytes.subspan(8, 4));
    }

    return AvpView {code,
                    vendor,
                    flags,
                    avpLength,
                    paddedLength,
                    bytes.subspan(headerSize, avpLength - headerSize),
                    offset};
}
}  // namespace fastdiam

#endif
