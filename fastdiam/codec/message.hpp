#ifndef FASTDIAM_CORE_MESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_HPP

#include <cassert>
#include <cstdint>
#include <new>
#include <utility>

#include <yautils/intrusivePtr/ptr.hpp>

#include <fastdiam/codec/avp.hpp>
#include <fastdiam/codec/message/baseMessage.hpp>
#include <fastdiam/codec/message/messageKey.hpp>

namespace fastdiam
{
template <class MessageT>
using MessagePtr = yautils::intrusive::Ptr<MessageT>;

template <GroupedValue      DataT,
          ApplicationIdType ApplicationIdT,
          CommandCodeType   CommandCodeT,
          MessageType       messageType,
          ProxiablePolicy   proxiablePolicy = ProxiablePolicy::NotAllowed>
requires(CommandCodeT::hasFixedCommandCode or not ApplicationIdT::hasFixedApplicationId)
class Message final : public BaseMessage, public DataT
{
public:
    using DataType = DataT;

    static constexpr bool          hasFixedApplicationId = ApplicationIdT::hasFixedApplicationId;
    static constexpr std::uint32_t applicationId         = []() consteval
    {
        if constexpr (ApplicationIdT::hasFixedApplicationId)
        {
            return ApplicationIdT::value;
        }
        else
        {
            return std::uint32_t {0};
        }
    }();
    static constexpr bool          hasFixedCommandCode = CommandCodeT::hasFixedCommandCode;
    static constexpr std::uint32_t commandCode         = []() consteval
    {
        if constexpr (CommandCodeT::hasFixedCommandCode)
        {
            return CommandCodeT::value;
        }
        else
        {
            return std::uint32_t {0};
        }
    }();
    static constexpr MessageType kind             = messageType;
    static constexpr bool        isRequest        = messageType == MessageType::Request;
    static constexpr bool        isError          = messageType == MessageType::Error;
    static constexpr bool        proxiableAllowed = proxiablePolicy == ProxiablePolicy::Allowed;

    [[nodiscard]] static constexpr bool matches(const DiamHeader& header) noexcept
    {
        if constexpr (hasFixedApplicationId)
        {
            if (header.getApplicationId() != applicationId)
            {
                return false;
            }
        }
        if constexpr (hasFixedCommandCode)
        {
            if (header.getCommandCode() != commandCode)
            {
                return false;
            }
        }
        return header.hasFlag(CommandFlag::Request) == isRequest and header.hasFlag(CommandFlag::Error) == isError;
    }

    [[nodiscard]] static MessagePtr<Message> create(const DiamHeader& header, ArenaPtr arena = {}) noexcept
    {
        if (not matches(header)) [[unlikely]]
        {
            return {};
        }
        if (not proxiableAllowed and header.hasFlag(CommandFlag::Proxiable)) [[unlikely]]
        {
            return {};
        }
        if (not arena)
        {
            arena = yautils::allocators::Arena::create();
            if (not arena) [[unlikely]]
            {
                return {};
            }
        }
        auto* arenaRaw = arena.get();
        auto* storage  = arenaRaw->allocate(sizeof(Message), alignof(Message));
        if (storage == nullptr) [[unlikely]]
        {
            return {};
        }
        auto*               created = ::new(static_cast<void*>(storage)) Message(header, arena);
        MessagePtr<Message> result(created);
        if (not details::requiredGroupedFieldsMaterialized(static_cast<const DataT&>(*result))) [[unlikely]]
        {
            return {};
        }
        result->adoptArena(std::move(arena));
        return result;
    }

    // Low-level fast path: borrows arena and steals its ownership only on success.
    [[nodiscard]] static MessagePtr<Message> createFromBorrowedArena(const DiamHeader& header, ArenaPtr& arena) noexcept
    {
        assert(arena);
        auto* arenaRaw = arena.get();
        auto* storage  = arenaRaw->allocate(sizeof(Message), alignof(Message));
        if (storage == nullptr) [[unlikely]]
        {
            return {};
        }
        auto* created = ::new(static_cast<void*>(storage)) Message(header, arena);
        if (not details::requiredGroupedFieldsMaterialized(static_cast<const DataT&>(*created))) [[unlikely]]
        {
            MessagePtr<Message> cleanup(created);
            return {};
        }
        created->adoptArena(std::move(arena));
        return MessagePtr<Message>(created);
    }

    [[nodiscard]] static MessagePtr<Message> create(std::uint32_t hopByHopId,
                                                    std::uint32_t endToEndId,
                                                    bool          proxiable     = false,
                                                    bool          retransmitted = false,
                                                    ArenaPtr      arena         = {}) noexcept
    requires hasFixedApplicationId
    {
        using Info = Message;
        return createWithApplicationId(Info::applicationId,
                                       hopByHopId,
                                       endToEndId,
                                       proxiable,
                                       retransmitted,
                                       std::move(arena));
    }

    [[nodiscard]] static MessagePtr<Message> createWithApplicationId(std::uint32_t applicationId,
                                                                     std::uint32_t hopByHopId,
                                                                     std::uint32_t endToEndId,
                                                                     bool          proxiable     = false,
                                                                     bool          retransmitted = false,
                                                                     ArenaPtr      arena         = {}) noexcept
    requires hasFixedCommandCode
    {
        using Info = Message;
        return createWithApplicationIdAndCommandCode(applicationId,
                                                     Info::commandCode,
                                                     hopByHopId,
                                                     endToEndId,
                                                     proxiable,
                                                     retransmitted,
                                                     std::move(arena));
    }

    [[nodiscard]] static MessagePtr<Message> createWithApplicationIdAndCommandCode(std::uint32_t applicationId,
                                                                                   std::uint32_t commandCode,
                                                                                   std::uint32_t hopByHopId,
                                                                                   std::uint32_t endToEndId,
                                                                                   bool          proxiable     = false,
                                                                                   bool          retransmitted = false,
                                                                                   ArenaPtr      arena = {}) noexcept
    {
        using Info = Message;

        if (retransmitted and Info::kind != MessageType::Request) [[unlikely]]
        {
            return {};
        }
        if (proxiable and not Info::proxiableAllowed) [[unlikely]]
        {
            return {};
        }
        if constexpr (Info::hasFixedCommandCode)
        {
            if (commandCode != Info::commandCode) [[unlikely]]
            {
                return {};
            }
        }
        else if (commandCode > 0xFFFFFFU) [[unlikely]]
        {
            return {};
        }

        std::uint8_t flags = 0;
        if constexpr (Info::kind == MessageType::Request)
        {
            flags |= static_cast<std::uint8_t>(CommandFlag::Request);
        }
        if constexpr (Info::kind == MessageType::Error)
        {
            flags |= static_cast<std::uint8_t>(CommandFlag::Error);
        }
        if (proxiable)
        {
            flags |= static_cast<std::uint8_t>(CommandFlag::Proxiable);
        }
        if (retransmitted)
        {
            flags |= static_cast<std::uint8_t>(CommandFlag::Retransmitted);
        }

        const DiamHeader header {
            diameterVersion,
            flags,
            commandCode,
            applicationId,
            hopByHopId,
            endToEndId,
        };

        return Message::create(header, std::move(arena));
    }

private:
    Message(const DiamHeader& header, ArenaPtr& arena) noexcept : BaseMessage(header, ArenaPtr {}), DataT()
    {
        assert(matches(header));
        assert(arena);
        static_cast<void>(details::bindArenaToData(static_cast<DataT&>(*this), arena.get()));
    }
};

}  // namespace fastdiam

#endif
