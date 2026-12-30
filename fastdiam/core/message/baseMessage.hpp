#ifndef FASTDIAM_CORE_MESSAGE_BASEMESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_BASEMESSAGE_HPP

#include <concepts>
#include <utility>

#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/error.hpp>
#include <fastdiam/core/header.hpp>
#include <fastdiam/core/message/messageInfo.hpp>

namespace fastdiam
{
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

}  // namespace fastdiam

#endif
