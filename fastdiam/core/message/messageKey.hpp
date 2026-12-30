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

}  // namespace fastdiam

#endif
