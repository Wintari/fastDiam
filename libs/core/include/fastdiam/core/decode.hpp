#ifndef FASTDIAM_CORE_DECODE_HPP
#define FASTDIAM_CORE_DECODE_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <numeric>
#include <span>

#include <yautils/expected.hpp>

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

[[nodiscard]] inline yautils::Expected<DiamHeader, yautils::intrusive::Ptr<Error>> decodeDiamHeader(
    std::span<const std::byte> message)
{
    assert(message.size() >= diamHeaderSize);
    if (message.size() < diamHeaderSize)
    {
        std::terminate();
    }

    const auto       messageLength = details::loadBigEndian(message.subspan(1, 3));
    const DiamHeader header {
        .version       = std::to_integer<std::uint8_t>(message.front()),
        .commandFlags  = std::to_integer<std::uint8_t>(message.subspan(4, 1).front()),
        .commandCode   = details::loadBigEndian(message.subspan(5, 3)),
        .applicationId = details::loadBigEndian(message.subspan(8, 4)),
        .hopByHopId    = details::loadBigEndian(message.subspan(12, 4)),
        .endToEndId    = details::loadBigEndian(message.subspan(16, 4)),
    };

    if (header.version != diameterVersion)
    {
        return yautils::Expected<DiamHeader, yautils::intrusive::Ptr<Error>>(
            yautils::makeUnexpected(details::makeDecodeError<UnsupportedVersionError>(header)));
    }

    if (messageLength != message.size() or messageLength % 4U != 0U)
    {
        return yautils::Expected<DiamHeader, yautils::intrusive::Ptr<Error>>(yautils::makeUnexpected(
            details::makeDecodeError<InvalidMessageLengthError>(header, messageLength, message.size())));
    }

    const bool isRequest = header.hasFlag(CommandFlag::Request);
    if ((isRequest and header.hasFlag(CommandFlag::Error)) or
        (not isRequest and header.hasFlag(CommandFlag::Retransmitted)))
    {
        return yautils::Expected<DiamHeader, yautils::intrusive::Ptr<Error>>(
            yautils::makeUnexpected(details::makeDecodeError<InvalidHeaderFlagsError>(header)));
    }

    return header;
}
}  // namespace fastdiam

#endif
