#ifndef FASTDIAM_CORE_MESSAGE_MESSAGEKEY_HPP
#define FASTDIAM_CORE_MESSAGE_MESSAGEKEY_HPP

#include <concepts>
#include <cstdint>

namespace fastdiam
{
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

}  // namespace fastdiam

#endif
