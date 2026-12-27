#ifndef FASTDIAM_CORE_DECODE_HPP
#define FASTDIAM_CORE_DECODE_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>

#include <yautils/expected.hpp>

#include <fastdiam/core/decoder/avpDecoder.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/header.hpp>

namespace fastdiam
{
[[nodiscard]] inline yautils::Expected<DiamHeader, ErrorPtr> decodeDiamHeader(std::span<const std::byte>  message,
                                                                              yautils::allocators::Arena* arena)
{
    assert(message.size() >= diamHeaderSize);
    if (message.size() < diamHeaderSize)
    {
        std::terminate();
    }

    const auto       messageLength = details::loadBigEndian<std::uint32_t>(message.subspan(1, 3));
    const DiamHeader header {std::to_integer<std::uint8_t>(message.front()),
                             std::to_integer<std::uint8_t>(message.subspan(4, 1).front()),
                             details::loadBigEndian<std::uint32_t>(message.subspan(5, 3)),
                             details::loadBigEndian<std::uint32_t>(message.subspan(8, 4)),
                             details::loadBigEndian<std::uint32_t>(message.subspan(12, 4)),
                             details::loadBigEndian<std::uint32_t>(message.subspan(16, 4))};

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
