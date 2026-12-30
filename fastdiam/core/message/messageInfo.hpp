#ifndef FASTDIAM_CORE_MESSAGE_MESSAGEINFO_HPP
#define FASTDIAM_CORE_MESSAGE_MESSAGEINFO_HPP

#include <cstdint>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/header.hpp>
#include <fastdiam/core/message/messageKey.hpp>

namespace fastdiam
{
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
requires(Id <= 0xFFFFFFU)
struct CommandCode
{
    static constexpr std::uint32_t value               = Id;
    static constexpr bool          hasFixedCommandCode = true;
};

struct AnyCommandCode
{
    static constexpr bool hasFixedCommandCode = false;
};

template <class ApplicationIdT>
concept ApplicationIdType = requires { ApplicationIdT::hasFixedApplicationId; };

template <class CommandCodeT>
concept CommandCodeType = requires { CommandCodeT::hasFixedCommandCode; };

template <GroupedValue      DataT,
          ApplicationIdType ApplicationIdT,
          CommandCodeType   CommandCodeT,
          MessageType       messageType,
          ProxiablePolicy   proxiablePolicy = ProxiablePolicy::NotAllowed>
requires(CommandCodeT::hasFixedCommandCode or not ApplicationIdT::hasFixedApplicationId)
class Message;

template <GroupedValue      DataT,
          ApplicationIdType ApplicationIdT,
          CommandCodeType   CommandCodeT,
          MessageType       messageType,
          ProxiablePolicy   proxiablePolicy>
requires(CommandCodeT::hasFixedCommandCode or not ApplicationIdT::hasFixedApplicationId)
struct MessageInfo<Message<DataT, ApplicationIdT, CommandCodeT, messageType, proxiablePolicy>>
{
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
};

}  // namespace fastdiam

#endif
