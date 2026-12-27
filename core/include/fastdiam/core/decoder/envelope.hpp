#ifndef FASTDIAM_CORE_DECODER_ENVELOPE_HPP
#define FASTDIAM_CORE_DECODER_ENVELOPE_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <numeric>
#include <span>

#include <yautils/expected.hpp>

#include <fastdiam/core/arena.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/header.hpp>

namespace fastdiam
{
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
}  // namespace details

[[nodiscard]] inline yautils::Expected<DiamHeader, ErrorPtr> decodeDiamHeader(std::span<const std::byte>  message,
                                                                              yautils::allocators::Arena* arena)
{
    assert(message.size() >= diamHeaderSize);
    if (message.size() < diamHeaderSize)
    {
        std::terminate();
    }

    const auto       messageLength = details::loadBigEndian(message.subspan(1, 3));
    const DiamHeader header {std::to_integer<std::uint8_t>(message.front()),
                             std::to_integer<std::uint8_t>(message.subspan(4, 1).front()),
                             details::loadBigEndian(message.subspan(5, 3)),
                             details::loadBigEndian(message.subspan(8, 4)),
                             details::loadBigEndian(message.subspan(12, 4)),
                             details::loadBigEndian(message.subspan(16, 4))};

    if (header.version() != diameterVersion)
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(
            yautils::makeUnexpected(details::makeDecodeError<UnsupportedVersionError>(arena, header)));
    }

    if (messageLength != message.size() or messageLength % 4U != 0U)
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(yautils::makeUnexpected(
            details::makeDecodeError<InvalidMessageLengthError>(arena, header, messageLength, message.size())));
    }

    const bool isRequest = header.hasFlag(CommandFlag::Request);
    if ((isRequest and header.hasFlag(CommandFlag::Error)) or
        (not isRequest and header.hasFlag(CommandFlag::Retransmitted)))
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(
            yautils::makeUnexpected(details::makeDecodeError<InvalidHeaderFlagsError>(arena, header)));
    }

    return header;
}
}  // namespace fastdiam

#endif
