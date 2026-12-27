#ifndef FASTDIAM_CORE_DECODE_HPP
#define FASTDIAM_CORE_DECODE_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>
#include <utility>

#include <yautils/allocators/blockSource.hpp>
#include <yautils/expected.hpp>

#include <fastdiam/core/decoder/avpDecoder.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/header.hpp>

namespace fastdiam
{

[[nodiscard]] inline yautils::Expected<DiamHeader, ErrorPtr> decodeDiamHeader(std::span<const std::byte>  message,
                                                                              yautils::allocators::Arena* arena);

namespace details
{
template <class TypedMessageT>
[[nodiscard]] yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr> decodeTypedMessageAfterHeader(
    const DiamHeader&          header,
    std::span<const std::byte> message,
    const ArenaPtr&            arena) noexcept
{
    if (not MessageInfo<TypedMessageT>::matches(header))
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(
            yautils::makeUnexpected(makeDecodeError<UnknownMessageTypeError>(arena.get(), header)));
    }

    auto* created = arena->create<TypedMessageT>(header, arena);
    if (created == nullptr)
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(
            yautils::makeUnexpected(makeDecodeError<OutOfMemoryError>(arena.get(), header, sizeof(TypedMessageT))));
    }
    MessagePtr<TypedMessageT> messageResult(created);

    auto error = decodeAvpFields(static_cast<MessageInfo<TypedMessageT>::DataType&>(*messageResult),
                                 header,
                                 message.subspan(diamHeaderSize),
                                 diamHeaderSize,
                                 arena.get());
    if (error)
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(error));
    }
    return messageResult;
}

[[nodiscard]] constexpr std::uint64_t messageRouteKey(std::uint32_t applicationId,
                                                      std::uint32_t commandCode,
                                                      MessageType   kind) noexcept
{
    return (static_cast<std::uint64_t>(applicationId) << 32U) | (static_cast<std::uint64_t>(commandCode) << 2U) |
           static_cast<std::uint8_t>(kind);
}

[[nodiscard]] inline MessageType messageTypeFromHeader(const DiamHeader& header) noexcept
{
    if (header.hasFlag(CommandFlag::Request))
    {
        return MessageType::Request;
    }
    if (header.hasFlag(CommandFlag::Error))
    {
        return MessageType::Error;
    }
    return MessageType::Answer;
}

template <class TypedMessageT>
[[nodiscard]] consteval std::uint64_t messageRouteKeyFor() noexcept
{
    using Info = MessageInfo<TypedMessageT>;
    static_assert(Info::commandCode <= 0xFFFFFFU);
    return messageRouteKey(Info::applicationId, Info::commandCode, Info::kind);
}

template <class TypedMessageT>
[[nodiscard]] yautils::Expected<BaseMessagePtr, ErrorPtr> decodeRoutedMessage(const DiamHeader&          header,
                                                                              std::span<const std::byte> message,
                                                                              const ArenaPtr&            arena) noexcept
{
    auto typedResult = decodeTypedMessageAfterHeader<TypedMessageT>(header, message, arena);
    if (not typedResult.hasValue())
    {
        return yautils::Expected<BaseMessagePtr, ErrorPtr>(yautils::makeUnexpected(typedResult.error()));
    }
    return yautils::Expected<BaseMessagePtr, ErrorPtr>(BaseMessagePtr(typedResult.value()));
}

template <class Registry>
[[nodiscard]] yautils::Expected<BaseMessagePtr, ErrorPtr> decodeWithArena(std::span<const std::byte> message,
                                                                          const ArenaPtr&            arena) noexcept
{
    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue())
    {
        return yautils::Expected<BaseMessagePtr, ErrorPtr>(yautils::makeUnexpected(headerResult.error()));
    }

    const auto& header = headerResult.value();
    const auto  key    = messageRouteKey(header.applicationId(), header.commandCode(), messageTypeFromHeader(header));
    const auto* route  = Registry::table.find(key);
    if (route == nullptr)
    {
        return yautils::Expected<BaseMessagePtr, ErrorPtr>(
            yautils::makeUnexpected(makeDecodeError<UnknownMessageTypeError>(arena.get(), header)));
    }
    return route->decode(header, message, arena);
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

    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue())
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(headerResult.error()));
    }

    return details::decodeTypedMessageAfterHeader<TypedMessageT>(headerResult.value(), message, arena);
}

template <class TypedMessageT, class SourceT>
requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; } and
         yautils::allocators::BlockSource<SourceT>
[[nodiscard]] yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr> decodeTypedMessage(
    std::span<const std::byte> message,
    SourceT&                   source) noexcept
{
    auto arena = yautils::allocators::makeArena(source);
    if (not arena)
    {
        std::terminate();
    }

    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue())
    {
        return yautils::Expected<MessagePtr<TypedMessageT>, ErrorPtr>(yautils::makeUnexpected(headerResult.error()));
    }

    return details::decodeTypedMessageAfterHeader<TypedMessageT>(headerResult.value(), message, arena);
}

struct MessageRoute
{
    using DecodeFunction = yautils::Expected<BaseMessagePtr, ErrorPtr> (*)(const DiamHeader&,
                                                                           std::span<const std::byte>,
                                                                           const ArenaPtr&) noexcept;

    DecodeFunction decode = nullptr;
};

template <class... MessageTs>
struct MessageRegistry
{
    static_assert(sizeof...(MessageTs) > 0);
    static_assert((... and std::derived_from<MessageTs, BaseMessage>) and
                  (... and requires { MessageInfo<MessageTs>::applicationId; }));

    static constexpr auto entries = std::array<std::pair<std::uint64_t, MessageRoute>, sizeof...(MessageTs)> {
        std::pair<std::uint64_t, MessageRoute> {
                                                details::messageRouteKeyFor<MessageTs>(),
                                                MessageRoute {&details::decodeRoutedMessage<MessageTs>},
                                                }
          ...
    };
    static constexpr auto table = yautils::staticHash::makeMap<entries>();
};

template <class Registry>
[[nodiscard]] inline yautils::Expected<BaseMessagePtr, ErrorPtr> decode(std::span<const std::byte> message) noexcept
{
    auto arena = yautils::allocators::makeArena();
    if (not arena)
    {
        std::terminate();
    }
    return details::decodeWithArena<Registry>(message, arena);
}

template <class Registry, class SourceT>
requires yautils::allocators::BlockSource<SourceT>
[[nodiscard]] inline yautils::Expected<BaseMessagePtr, ErrorPtr> decode(std::span<const std::byte> message,
                                                                        SourceT&                   source) noexcept
{
    auto arena = yautils::allocators::makeArena(source);
    if (not arena)
    {
        std::terminate();
    }
    return details::decodeWithArena<Registry>(message, arena);
}

}  // namespace fastdiam

#endif
