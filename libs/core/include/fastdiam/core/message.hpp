#ifndef FASTDIAM_CORE_MESSAGE_HPP
#define FASTDIAM_CORE_MESSAGE_HPP

#include <cassert>
#include <concepts>
#include <cstdint>
#include <utility>

#include <yautils/allocators/arena.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/header.hpp>

namespace fastdiam
{
template <class MessageT>
using MessagePtr = yautils::intrusive::Ptr<MessageT>;

enum class MessageKind : std::uint8_t
{
    Request,
    Answer,
    Error,
};

template <class TypedMessageT>
struct MessageInfo;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeValue, MessageKind kindValue>
class Message;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeValue, MessageKind kindValue>
struct MessageInfo<Message<DataT, applicationIdValue, commandCodeValue, kindValue>>
{
    using DataType = DataT;

    static constexpr std::uint32_t applicationId = applicationIdValue;
    static constexpr std::uint32_t commandCode   = commandCodeValue;
    static constexpr MessageKind   kind          = kindValue;
    static constexpr bool          isRequest     = kindValue == MessageKind::Request;
    static constexpr bool          isError       = kindValue == MessageKind::Error;

    [[nodiscard]] static constexpr bool matches(const DiamHeader& header) noexcept
    {
        return header.applicationId == applicationId and header.commandCode == commandCode and
               header.hasFlag(CommandFlag::Request) == isRequest and header.hasFlag(CommandFlag::Error) == isError;
    }
};

class BaseMessage : public DiamHeader, public yautils::intrusive::RefCounted<BaseMessage>
{
public:
    BaseMessage(const BaseMessage&)            = delete;
    BaseMessage& operator=(const BaseMessage&) = delete;
    BaseMessage(BaseMessage&&)                 = delete;
    BaseMessage& operator=(BaseMessage&&)      = delete;

    yautils::intrusive::Ptr<yautils::allocators::Arena> arena;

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
    BaseMessage(const DiamHeader& headerValue, yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue) noexcept
        : DiamHeader(headerValue)
        , arena(std::move(arenaValue))
    {
    }
};

using BaseMessagePtr = yautils::intrusive::Ptr<BaseMessage>;

template <class DataT, std::uint32_t applicationIdValue, std::uint32_t commandCodeValue, MessageKind kindValue>
class Message final : public BaseMessage, public DataT
{
public:
    using DataType = DataT;

    Message(const DiamHeader& headerValue, yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue) noexcept
        : BaseMessage(headerValue, std::move(arenaValue))
        , DataT()
    {
        assert(MessageInfo<Message>::matches(headerValue));
        assert(this->arena);
        details::bindArena(static_cast<DataT&>(*this), *this->arena);
    }
};

template <class TypedMessageT>
requires std::derived_from<TypedMessageT, BaseMessage> and requires { MessageInfo<TypedMessageT>::applicationId; }
[[nodiscard]] MessagePtr<TypedMessageT> makeMessage(std::uint32_t hopByHopId,
                                                    std::uint32_t endToEndId,
                                                    bool          proxiable     = false,
                                                    bool          retransmitted = false) noexcept
{
    using Info = MessageInfo<TypedMessageT>;

    if (retransmitted and Info::kind != MessageKind::Request)
    {
        return {};
    }

    std::uint8_t flags = 0;
    if constexpr (Info::kind == MessageKind::Request)
    {
        flags |= static_cast<std::uint8_t>(CommandFlag::Request);
    }
    if constexpr (Info::kind == MessageKind::Error)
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
        .version       = diameterVersion,
        .commandFlags  = flags,
        .commandCode   = Info::commandCode,
        .applicationId = Info::applicationId,
        .hopByHopId    = hopByHopId,
        .endToEndId    = endToEndId,
    };

    auto arena = yautils::allocators::makeArena();
    if (not arena)
    {
        return {};
    }
    return yautils::intrusive::make<TypedMessageT>(header, std::move(arena));
}
}  // namespace fastdiam

#endif
