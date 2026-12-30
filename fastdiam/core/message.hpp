#ifndef FASTDIAM_CORE_MESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_HPP

#include <cassert>
#include <concepts>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>

#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/header.hpp>

namespace fastdiam
{
template <class MessageT>
using MessagePtr = yautils::intrusive::Ptr<MessageT>;

enum class MessageType : std::uint8_t
{
    Request,
    Answer,
    Error,
};

enum class ProxiablePolicy : std::uint8_t
{
    NotAllowed,
    Allowed,
};

template <class MessageT>
struct MessageInfo;

template <std::uint32_t Id>
struct ApplicationId
{
    static constexpr std::uint32_t value                 = Id;
    static constexpr bool          hasFixedApplicationId = true;
};

struct AnyApplicationId
{
    static constexpr bool hasFixedApplicationId = false;
};

template <std::uint32_t Id>
struct CommandCode
{
    static constexpr std::uint32_t value               = Id;
    static constexpr bool          hasFixedCommandCode = true;
};

struct AnyCommandCode
{
    static constexpr bool hasFixedCommandCode = false;
};

template <class CommandCodeT>
struct CommandCodeInfo;

template <std::uint32_t Id>
struct CommandCodeInfo<CommandCode<Id>>
{
    static constexpr bool          hasFixedCommandCode = true;
    static constexpr std::uint32_t commandCode         = Id;
    static_assert(Id <= 0xFFFFFFU, "Diameter command code must fit in 24 bits");
};

template <>
struct CommandCodeInfo<AnyCommandCode>
{
    static constexpr bool hasFixedCommandCode = false;
};

template <class DataT,
          class ApplicationIdT,
          class CommandCodeT,
          MessageType     messageType,
          ProxiablePolicy proxiablePolicy = ProxiablePolicy::NotAllowed>
class Message;

template <class DataT,
          class ApplicationIdT,
          class CommandCodeT,
          MessageType     messageType,
          ProxiablePolicy proxiablePolicy>
struct MessageInfo<Message<DataT, ApplicationIdT, CommandCodeT, messageType, proxiablePolicy>>
    : CommandCodeInfo<CommandCodeT>
{
    using DataType          = DataT;
    using CommandCodeTraits = CommandCodeInfo<CommandCodeT>;

    static_assert(requires { ApplicationIdT::hasFixedApplicationId; });
    static_assert(requires { CommandCodeT::hasFixedCommandCode; });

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
    static_assert(CommandCodeTraits::hasFixedCommandCode or not hasFixedApplicationId,
                  "AnyCommandCode messages must use AnyApplicationId");
    static constexpr MessageType kind             = messageType;
    static constexpr bool        isRequest        = messageType == MessageType::Request;
    static constexpr bool        isError          = messageType == MessageType::Error;
    static constexpr bool        proxiableAllowed = proxiablePolicy == ProxiablePolicy::Allowed;

    [[nodiscard]] static constexpr bool matches(const DiamHeader& header) noexcept
    {
        if constexpr (hasFixedApplicationId)
        {
            if (header.applicationId() != applicationId)
            {
                return false;
            }
        }
        if constexpr (CommandCodeTraits::hasFixedCommandCode)
        {
            if (header.commandCode() != CommandCodeTraits::commandCode)
            {
                return false;
            }
        }
        return header.hasFlag(CommandFlag::Request) == isRequest and header.hasFlag(CommandFlag::Error) == isError;
    }
};

class BaseMessage;

// Message lives in its Arena. RefCounted::release moves this deleter to a local before
// invoking it, so the arena outlives the Message destructor and frees the block afterwards.
class MessageDeleter
{
public:
    explicit MessageDeleter(ArenaPtr arena) noexcept : arena(std::move(arena)) {}

    void operator()(BaseMessage* message) noexcept;

private:
    ArenaPtr arena;
};

class BaseMessage : public DiamHeader, public yautils::intrusive::RefCounted<BaseMessage, MessageDeleter>
{
public:
    BaseMessage(const BaseMessage&)            = delete;
    BaseMessage& operator=(const BaseMessage&) = delete;
    BaseMessage(BaseMessage&&)                 = delete;
    BaseMessage& operator=(BaseMessage&&)      = delete;

    template <class MessageT>
    requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; }
    [[nodiscard]] MessageT* as() noexcept
    {
        if (not MessageInfo<MessageT>::matches(*this))
        {
            return nullptr;
        }
        return static_cast<MessageT*>(this);
    }

    template <class MessageT>
    requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; }
    [[nodiscard]] const MessageT* as() const noexcept
    {
        if (not MessageInfo<MessageT>::matches(*this))
        {
            return nullptr;
        }
        return static_cast<const MessageT*>(this);
    }

    virtual ~BaseMessage() noexcept = default;

protected:
    BaseMessage(const DiamHeader& header, ArenaPtr arena) noexcept
        : DiamHeader(header)
        , yautils::intrusive::RefCounted<BaseMessage, MessageDeleter>(MessageDeleter {std::move(arena)})
    {
    }

    // Attach ownership to a freshly constructed Message whose arena was only borrowed during validation.
    void adoptArena(ArenaPtr arena) noexcept { this->deleter = MessageDeleter {std::move(arena)}; }
};

inline void MessageDeleter::operator()(BaseMessage* message) noexcept
{
    message->~BaseMessage();
}

using BaseMessagePtr = yautils::intrusive::Ptr<BaseMessage>;

template <class DataT,
          class ApplicationIdT,
          class CommandCodeT,
          MessageType     messageType,
          ProxiablePolicy proxiablePolicy>
class Message final : public BaseMessage, public DataT
{
public:
    using DataType = DataT;

    [[nodiscard]] static MessagePtr<Message> create(const DiamHeader& header, ArenaPtr arena = {}) noexcept
    {
        if (not MessageInfo<Message>::matches(header)) [[unlikely]]
        {
            return {};
        }
        if (not MessageInfo<Message>::proxiableAllowed and header.hasFlag(CommandFlag::Proxiable)) [[unlikely]]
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
    {
        static_assert(MessageInfo<Message>::hasFixedApplicationId,
                      "AnyApplicationId messages require createWithApplicationId()");
        using Info = MessageInfo<Message>;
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
    {
        static_assert(MessageInfo<Message>::hasFixedCommandCode,
                      "AnyCommandCode messages require createWithApplicationIdAndCommandCode()");
        using Info = MessageInfo<Message>;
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
        using Info = MessageInfo<Message>;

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
        assert(MessageInfo<Message>::matches(header));
        assert(arena);
        static_cast<void>(details::bindArenaToData(static_cast<DataT&>(*this), arena.get()));
    }
};

}  // namespace fastdiam

#endif
