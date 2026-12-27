#ifndef FASTDIAM_CORE_MESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_HPP

#include <cassert>
#include <concepts>
#include <cstdint>
#include <new>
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

template <class TypedMessageT>
struct MessageInfo;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeValue, MessageType kindValue>
class Message;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeValue, MessageType kindValue>
struct MessageInfo<Message<DataT, applicationIdValue, commandCodeValue, kindValue>>
{
    using DataType = DataT;

    static_assert(commandCodeValue <= 0xFFFFFFU, "Diameter command code must fit in 24 bits");

    static constexpr std::uint32_t applicationId = applicationIdValue;
    static constexpr std::uint32_t commandCode   = commandCodeValue;
    static constexpr MessageType   kind          = kindValue;
    static constexpr bool          isRequest     = kindValue == MessageType::Request;
    static constexpr bool          isError       = kindValue == MessageType::Error;

    [[nodiscard]] static constexpr bool matches(const DiamHeader& header) noexcept
    {
        return header.applicationId() == applicationId and header.commandCode() == commandCode and
               header.hasFlag(CommandFlag::Request) == isRequest and header.hasFlag(CommandFlag::Error) == isError;
    }
};

class BaseMessage;

// Message lives in its Arena. RefCounted::release moves this deleter to a local before
// invoking it, so the arena outlives the Message destructor and frees the block afterwards.
class MessageDeleter
{
public:
    explicit MessageDeleter(ArenaPtr arenaValue) noexcept : arena(std::move(arenaValue)) {}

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

    template <class TypedMessageT>
    requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; }
    [[nodiscard]] TypedMessageT* as() noexcept
    {
        if (not MessageInfo<TypedMessageT>::matches(*this))
        {
            return nullptr;
        }
        return static_cast<TypedMessageT*>(this);
    }

    template <class TypedMessageT>
    requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; }
    [[nodiscard]] const TypedMessageT* as() const noexcept
    {
        if (not MessageInfo<TypedMessageT>::matches(*this))
        {
            return nullptr;
        }
        return static_cast<const TypedMessageT*>(this);
    }

    virtual ~BaseMessage() noexcept = default;

protected:
    BaseMessage(const DiamHeader& headerValue, ArenaPtr arenaValue) noexcept
        : DiamHeader(headerValue)
        , yautils::intrusive::RefCounted<BaseMessage, MessageDeleter>(MessageDeleter {std::move(arenaValue)})
    {
    }
};

inline void MessageDeleter::operator()(BaseMessage* message) noexcept
{
    message->~BaseMessage();
}

using BaseMessagePtr = yautils::intrusive::Ptr<BaseMessage>;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeArg, MessageType kindValue>
class Message final : public BaseMessage, public DataT
{
public:
    using DataType = DataT;

    static_assert(commandCodeArg <= 0xFFFFFFU, "Diameter command code must fit in 24 bits");

    [[nodiscard]] static MessagePtr<Message> create(const DiamHeader& headerValue, ArenaPtr arenaValue = {}) noexcept
    {
        if (not MessageInfo<Message>::matches(headerValue))
        {
            return {};
        }
        if (not arenaValue)
        {
            arenaValue = yautils::allocators::Arena::create();
            if (not arenaValue)
            {
                return {};
            }
        }
        auto* storage = arenaValue->allocate(sizeof(Message), alignof(Message));
        if (storage == nullptr)
        {
            return {};
        }
        auto*               created = ::new(static_cast<void*>(storage)) Message(headerValue, arenaValue);
        MessagePtr<Message> result(created);
        if (not details::requiredGroupedFieldsMaterialized(static_cast<const DataT&>(*result)))
        {
            return {};
        }
        return result;
    }

    [[nodiscard]] static MessagePtr<Message> create(std::uint32_t hopByHopId,
                                                    std::uint32_t endToEndId,
                                                    bool          proxiable     = false,
                                                    bool          retransmitted = false,
                                                    ArenaPtr      arenaValue    = {}) noexcept
    {
        using Info = MessageInfo<Message>;

        if (retransmitted and Info::kind != MessageType::Request)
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
            Info::commandCode,
            Info::applicationId,
            hopByHopId,
            endToEndId,
        };

        return Message::create(header, std::move(arenaValue));
    }

private:
    Message(const DiamHeader& headerValue, const ArenaPtr& arenaValue) noexcept
        : BaseMessage(headerValue, arenaValue)
        , DataT()
    {
        assert(MessageInfo<Message>::matches(headerValue));
        assert(arenaValue);
        static_cast<void>(details::bindArenaToData(static_cast<DataT&>(*this), arenaValue.get()));
    }
};

}  // namespace fastdiam

#endif
