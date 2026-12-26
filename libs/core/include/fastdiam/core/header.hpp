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

// NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members): header fields are immutable after decode/make.
struct DiamHeader
{
    const std::uint8_t  version;
    const std::uint8_t  commandFlags;
    const std::uint32_t commandCode;
    const std::uint32_t applicationId;
    const std::uint32_t hopByHopId;
    const std::uint32_t endToEndId;

    [[nodiscard]] constexpr bool hasFlag(CommandFlag flag) const noexcept
    {
        return (commandFlags & static_cast<std::uint8_t>(flag)) != 0;
    }
};
// NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)
}  // namespace fastdiam

#endif
