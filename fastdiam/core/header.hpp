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

class DiamHeader
{
public:
    constexpr DiamHeader() noexcept = default;

    constexpr DiamHeader(std::uint8_t  version,
                         std::uint8_t  commandFlags,
                         std::uint32_t commandCode,
                         std::uint32_t applicationId,
                         std::uint32_t hopByHopId,
                         std::uint32_t endToEndId) noexcept
        : commandCode(commandCode)
        , applicationId(applicationId)
        , hopByHopId(hopByHopId)
        , endToEndId(endToEndId)
        , version(version)
        , commandFlags(commandFlags)
    {
    }

    [[nodiscard]] constexpr std::uint8_t  getVersion() const noexcept { return version; }
    [[nodiscard]] constexpr std::uint8_t  getCommandFlags() const noexcept { return commandFlags; }
    [[nodiscard]] constexpr std::uint32_t getCommandCode() const noexcept { return commandCode; }
    [[nodiscard]] constexpr std::uint32_t getApplicationId() const noexcept { return applicationId; }
    [[nodiscard]] constexpr std::uint32_t getHopByHopId() const noexcept { return hopByHopId; }
    [[nodiscard]] constexpr std::uint32_t getEndToEndId() const noexcept { return endToEndId; }

    [[nodiscard]] constexpr bool hasFlag(CommandFlag flag) const noexcept
    {
        return (commandFlags & static_cast<std::uint8_t>(flag)) != 0;
    }

private:
    std::uint32_t commandCode   = 0;
    std::uint32_t applicationId = 0;
    std::uint32_t hopByHopId    = 0;
    std::uint32_t endToEndId    = 0;
    std::uint8_t  version       = 0;
    std::uint8_t  commandFlags  = 0;
};

}  // namespace fastdiam

#endif
