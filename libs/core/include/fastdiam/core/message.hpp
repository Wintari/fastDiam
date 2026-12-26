#ifndef FASTDIAM_CORE_MESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_HPP

#include <concepts>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <yautils/allocators/arena.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/header.hpp>

namespace fastdiam
{
struct MessageKey
{
    std::uint32_t applicationId = 0;
    std::uint32_t commandCode   = 0;
    bool          isRequest     = false;
    bool          isError       = false;

    [[nodiscard]] constexpr bool operator==(const MessageKey& other) const noexcept = default;
};

template <class BodyT>
struct MessageTraits;

template <class BodyT>
concept MessageBody = std::is_class_v<BodyT> and requires { MessageTraits<BodyT>::messageKey; };

template <class BodyT>
class Message;

class BaseMessage : public DiamHeader, public yautils::intrusive::RefCounted<BaseMessage>
{
public:
    BaseMessage(const BaseMessage&)            = delete;
    BaseMessage& operator=(const BaseMessage&) = delete;
    BaseMessage(BaseMessage&&)                 = delete;
    BaseMessage& operator=(BaseMessage&&)      = delete;

    yautils::intrusive::Ptr<yautils::allocators::Arena> arena;

    template <class BodyT>
    requires MessageBody<BodyT>
    [[nodiscard]] BodyT* as() noexcept
    {
        constexpr auto key = MessageTraits<BodyT>::messageKey;
        if (applicationId != key.applicationId or commandCode != key.commandCode or
            hasFlag(CommandFlag::Request) != key.isRequest or hasFlag(CommandFlag::Error) != key.isError)
        {
            return nullptr;
        }
        return static_cast<Message<BodyT>*>(this);
    }

    template <class BodyT>
    requires MessageBody<BodyT>
    [[nodiscard]] const BodyT* as() const noexcept
    {
        constexpr auto key = MessageTraits<BodyT>::messageKey;
        if (applicationId != key.applicationId or commandCode != key.commandCode or
            hasFlag(CommandFlag::Request) != key.isRequest or hasFlag(CommandFlag::Error) != key.isError)
        {
            return nullptr;
        }
        return static_cast<const Message<BodyT>*>(this);
    }

    virtual ~BaseMessage() noexcept = default;

protected:
    BaseMessage(const DiamHeader& headerValue, yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue) noexcept
        : DiamHeader(headerValue)
        , arena(std::move(arenaValue))
    {
    }
};

template <class BodyT>
class Message final : public BaseMessage, public BodyT
{
public:
    static_assert(MessageBody<BodyT>, "Message<BodyT> requires MessageTraits<BodyT>::messageKey");

    Message(const DiamHeader& headerValue, yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue) noexcept
        : BaseMessage(headerValue, std::move(arenaValue))
        , BodyT()
    {
    }
};

template <class BodyT>
requires MessageBody<BodyT>
[[nodiscard]] yautils::intrusive::Ptr<Message<BodyT>> makeMessage(const DiamHeader& headerValue) noexcept
{
    auto arena = yautils::allocators::makeArena();
    if (not arena)
    {
        return {};
    }
    return yautils::intrusive::make<Message<BodyT>>(headerValue, std::move(arena));
}
}  // namespace fastdiam

#endif
