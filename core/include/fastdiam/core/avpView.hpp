#ifndef FASTDIAM_CORE_AVPVIEW_HPP
#define FASTDIAM_CORE_AVPVIEW_HPP

#include <cstddef>
#include <cstdint>
#include <span>

#include <yautils/expected.hpp>

#include <fastdiam/core/arena.hpp>
#include <fastdiam/core/decode.hpp>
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
    std::uint32_t              code         = 0;
    std::uint32_t              vendor       = 0;
    std::uint8_t               flags        = 0;
    std::uint32_t              length       = 0;
    std::size_t                paddedLength = 0;
    std::span<const std::byte> value;
    std::size_t                offset = 0;

    [[nodiscard]] constexpr bool hasFlag(AvpFlag flag) const noexcept
    {
        return (flags & static_cast<std::uint8_t>(flag)) != 0;
    }
};

namespace details
{
[[nodiscard]] constexpr std::size_t avpPaddedLength(std::size_t length) noexcept
{
    return (length + 3U) & ~std::size_t {3U};
}
}  // namespace details

[[nodiscard]] inline yautils::Expected<AvpView, ErrorPtr> decodeAvp(const DiamHeader&          header,
                                                                    std::span<const std::byte> bytes,
                                                                    const ArenaPtr&            arena,
                                                                    std::size_t                offset = 0)
{
    auto invalidLength = [&header, &arena](AvpContext contextValue) -> yautils::Expected<AvpView, ErrorPtr>
    {
        return yautils::Expected<AvpView, ErrorPtr>(
            yautils::makeUnexpected(details::makeDecodeError<InvalidAvpLengthError>(arena, header, contextValue)));
    };

    AvpContext context {};
    context.offset         = static_cast<std::uint32_t>(offset);
    context.availableBytes = static_cast<std::uint32_t>(bytes.size());
    if (bytes.size() < 8)
    {
        return invalidLength(context);
    }

    const auto code        = details::loadBigEndian(bytes.first(4));
    const auto flags       = std::to_integer<std::uint8_t>(bytes.subspan(4, 1).front());
    const auto avpLength   = details::loadBigEndian(bytes.subspan(5, 3));
    context.key.code       = code;
    context.flags          = flags;
    context.declaredLength = avpLength;

    const bool hasVendor  = (flags & static_cast<std::uint8_t>(AvpFlag::Vendor)) != 0;
    const auto headerSize = hasVendor ? 12U : 8U;
    if (avpLength < headerSize or avpLength > bytes.size())
    {
        return invalidLength(context);
    }

    const auto paddedLength = details::avpPaddedLength(avpLength);
    if (paddedLength > bytes.size())
    {
        return invalidLength(context);
    }

    if (hasVendor)
    {
        context.key.vendor = details::loadBigEndian(bytes.subspan(8, 4));
    }

    return AvpView {
        .code         = code,
        .vendor       = context.key.vendor,
        .flags        = flags,
        .length       = avpLength,
        .paddedLength = paddedLength,
        .value        = bytes.subspan(headerSize, avpLength - headerSize),
        .offset       = offset,
    };
}
}  // namespace fastdiam

#endif
