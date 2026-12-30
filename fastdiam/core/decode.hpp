#ifndef FASTDIAM_CORE_DECODE_HPP
#define FASTDIAM_CORE_DECODE_HPP

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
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

using DecodeResult = std::pair<BaseMessagePtr, ErrorPtr>;

template <class MessageT>
using MessageDecodeResult = std::pair<MessagePtr<MessageT>, ErrorPtr>;

[[nodiscard]] inline yautils::Expected<DiamHeader, ErrorPtr> decodeDiamHeader(std::span<const std::byte>  message,
                                                                              yautils::allocators::Arena* arena);

namespace details
{
// Takes arena by value so decodeMessagePayload can transfer ownership without addRef.
template <class MessageT>
[[nodiscard]] MessageDecodeResult<MessageT> decodeMessagePayload(const DiamHeader&          header,
                                                                 std::span<const std::byte> payload,
                                                                 ArenaPtr                   arena) noexcept
{
    using Info = MessageInfo<MessageT>;
    if (not Info::proxiableAllowed and header.hasFlag(CommandFlag::Proxiable)) [[unlikely]]
    {
        return {{}, InvalidHeaderFlagsError::create(header, ArenaPtr(arena.get()))};
    }

    auto* arenaPointer  = arena.get();
    auto  messageResult = MessageT::createFromBorrowedArena(header, arena);
    if (not messageResult) [[unlikely]]
    {
        return {{}, OutOfMemoryError::create(header, sizeof(MessageT), ArenaPtr(arena.get()))};
    }

    std::span<const std::byte> decodeBytes = payload;
    if (not payload.empty())
    {
        auto* const copiedPayload = arenaPointer->allocate(payload.size(), alignof(std::byte));
        if (copiedPayload == nullptr) [[unlikely]]
        {
            return {std::move(messageResult), OutOfMemoryError::create(header, payload.size(), ArenaPtr(arenaPointer))};
        }
        std::memcpy(copiedPayload, payload.data(), payload.size());
        decodeBytes = std::span<const std::byte>(copiedPayload, payload.size());
    }

    ErrorPtr error;
    static_cast<void>(decodeAvpFields(static_cast<MessageInfo<MessageT>::DataType&>(*messageResult),
                                      header,
                                      decodeBytes,
                                      diamHeaderSize,
                                      arenaPointer,
                                      error));
    return {std::move(messageResult), std::move(error)};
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

[[nodiscard]] constexpr std::uint64_t anyApplicationRouteKey(std::uint32_t commandCode, MessageType kind) noexcept
{
    return (std::uint64_t {0x3F} << 26U) | (static_cast<std::uint64_t>(commandCode) << 2U) |
           static_cast<std::uint8_t>(kind);
}

[[nodiscard]] constexpr std::uint64_t anyApplicationAnyCommandRouteKey(MessageType kind) noexcept
{
    return (std::uint64_t {0x3F} << 26U) | (std::uint64_t {0xFFFFFF} << 2U) | static_cast<std::uint8_t>(kind);
}

template <class MessageT>
[[nodiscard]] consteval std::uint64_t messageRouteKeyFor() noexcept
{
    using Info = MessageInfo<MessageT>;
    if constexpr (Info::hasFixedCommandCode)
    {
        static_assert(Info::commandCode <= 0xFFFFFFU);
        if constexpr (Info::hasFixedApplicationId)
        {
            return messageRouteKey(Info::applicationId, Info::commandCode, Info::kind);
        }
        else
        {
            return anyApplicationRouteKey(Info::commandCode, Info::kind);
        }
    }
    else
    {
        static_assert(not Info::hasFixedApplicationId, "AnyCommandCode messages must use AnyApplicationId");
        return anyApplicationAnyCommandRouteKey(Info::kind);
    }
}

template <class MessageT>
[[nodiscard]] DecodeResult decodeRoutedMessage(const DiamHeader&          header,
                                               std::span<const std::byte> message,
                                               const ArenaPtr&            arena) noexcept
{
    auto [messageResult, error] = decodeMessagePayload<MessageT>(header, message.subspan(diamHeaderSize), arena);
    if (not messageResult) [[unlikely]]
    {
        return {BaseMessagePtr {}, std::move(error)};
    }
    return {BaseMessagePtr(messageResult), std::move(error)};
}

template <class Registry>
[[nodiscard]] DecodeResult decodeWithArena(std::span<const std::byte> message, const ArenaPtr& arena) noexcept
{
    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue()) [[unlikely]]
    {
        return {BaseMessagePtr {}, std::move(headerResult.error())};
    }

    const auto& header = headerResult.value();
    const auto  kind   = messageTypeFromHeader(header);
    const auto* route  = Registry::table.find(messageRouteKey(header.applicationId(), header.commandCode(), kind));
    if (route == nullptr)
    {
        route = Registry::table.find(anyApplicationRouteKey(header.commandCode(), kind));
    }
    if (route == nullptr)
    {
        route = Registry::table.find(anyApplicationAnyCommandRouteKey(kind));
    }
    if (route == nullptr) [[unlikely]]
    {
        return {BaseMessagePtr {}, UnknownMessageTypeError::create(header, ArenaPtr(arena.get()))};
    }
    return route->decode(header, message, arena);
}

}  // namespace details

[[nodiscard]] inline yautils::Expected<DiamHeader, ErrorPtr> decodeDiamHeader(std::span<const std::byte>  message,
                                                                              yautils::allocators::Arena* arena)
{
    assert(message.size() >= diamHeaderSize);
    if (message.size() < diamHeaderSize) [[unlikely]]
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

    if (header.version() != diameterVersion) [[unlikely]]
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(
            yautils::makeUnexpected(UnsupportedVersionError::create(header, ArenaPtr(arena))));
    }

    if (messageLength != message.size() or messageLength % 4U != 0U) [[unlikely]]
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(yautils::makeUnexpected(
            InvalidMessageLengthError::create(header, messageLength, message.size(), ArenaPtr(arena))));
    }

    const bool isRequest = header.hasFlag(CommandFlag::Request);
    if ((isRequest and header.hasFlag(CommandFlag::Error)) or
        (not isRequest and header.hasFlag(CommandFlag::Retransmitted))) [[unlikely]]
    {
        return yautils::Expected<DiamHeader, ErrorPtr>(
            yautils::makeUnexpected(InvalidHeaderFlagsError::create(header, ArenaPtr(arena))));
    }

    return header;
}

template <class MessageT>
requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; }
[[nodiscard]] MessageDecodeResult<MessageT> decodeMessage(std::span<const std::byte> message) noexcept
{
    auto arena = yautils::allocators::Arena::create();
    if (not arena) [[unlikely]]
    {
        std::terminate();
    }

    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue()) [[unlikely]]
    {
        return {MessagePtr<MessageT> {}, std::move(headerResult.error())};
    }
    if (not MessageInfo<MessageT>::matches(headerResult.value())) [[unlikely]]
    {
        return {MessagePtr<MessageT> {}, UnknownMessageTypeError::create(headerResult.value(), ArenaPtr(arena.get()))};
    }

    return details::decodeMessagePayload<MessageT>(headerResult.value(),
                                                   message.subspan(diamHeaderSize),
                                                   std::move(arena));
}

template <class MessageT, class SourceT>
requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; } and
         yautils::allocators::BlockSource<SourceT>
[[nodiscard]] MessageDecodeResult<MessageT> decodeMessage(std::span<const std::byte> message, SourceT& source) noexcept
{
    auto arena = yautils::allocators::Arena::create(source);
    if (not arena) [[unlikely]]
    {
        std::terminate();
    }

    auto headerResult = decodeDiamHeader(message, arena.get());
    if (not headerResult.hasValue()) [[unlikely]]
    {
        return {MessagePtr<MessageT> {}, std::move(headerResult.error())};
    }
    if (not MessageInfo<MessageT>::matches(headerResult.value())) [[unlikely]]
    {
        return {MessagePtr<MessageT> {}, UnknownMessageTypeError::create(headerResult.value(), ArenaPtr(arena.get()))};
    }

    return details::decodeMessagePayload<MessageT>(headerResult.value(),
                                                   message.subspan(diamHeaderSize),
                                                   std::move(arena));
}

struct MessageRoute
{
    using DecodeFunction = DecodeResult (*)(const DiamHeader&, std::span<const std::byte>, const ArenaPtr&) noexcept;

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
[[nodiscard]] inline DecodeResult decode(std::span<const std::byte> message) noexcept
{
    auto arena = yautils::allocators::Arena::create();
    if (not arena) [[unlikely]]
    {
        std::terminate();
    }
    return details::decodeWithArena<Registry>(message, arena);
}

template <class Registry, class SourceT>
requires yautils::allocators::BlockSource<SourceT>
[[nodiscard]] inline DecodeResult decode(std::span<const std::byte> message, SourceT& source) noexcept
{
    auto arena = yautils::allocators::Arena::create(source);
    if (not arena) [[unlikely]]
    {
        std::terminate();
    }
    return details::decodeWithArena<Registry>(message, arena);
}

}  // namespace fastdiam

#endif
