#ifndef FASTDIAM_CORE_HEADER_HPP
#define FASTDIAM_CORE_HEADER_HPP

#include <cstddef>
#include <cstdint>

namespace fastdiam
{
inline constexpr std::size_t  diamHeaderSize  = 20;
inline constexpr std::uint8_t diameterVersion = 1;

enum class CommandFlag : std::uint8_t
{
    Request       = 0x80,
    Proxiable     = 0x40,
    Error         = 0x20,
    Retransmitted = 0x10,
};

struct DiamHeader
{
    std::uint8_t  version {};
    std::uint32_t messageLength {};
    std::uint8_t  commandFlags {};
    std::uint32_t commandCode {};
    std::uint32_t applicationId {};
    std::uint32_t hopByHopId {};
    std::uint32_t endToEndId {};

    [[nodiscard]] constexpr bool hasFlag(CommandFlag flag) const noexcept
    {
        return (commandFlags & static_cast<std::uint8_t>(flag)) != 0;
    }
};
}  // namespace fastdiam

#endif
