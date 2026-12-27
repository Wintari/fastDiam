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

    constexpr DiamHeader(std::uint8_t  versionValue,
                         std::uint8_t  commandFlagsValue,
                         std::uint32_t commandCodeValue,
                         std::uint32_t applicationIdValue,
                         std::uint32_t hopByHopIdValue,
                         std::uint32_t endToEndIdValue) noexcept
        : commandCodeValue(commandCodeValue)
        , applicationIdValue(applicationIdValue)
        , hopByHopIdValue(hopByHopIdValue)
        , endToEndIdValue(endToEndIdValue)
        , versionValue(versionValue)
        , commandFlagsValue(commandFlagsValue)
    {
    }

    [[nodiscard]] constexpr std::uint8_t  version() const noexcept { return versionValue; }
    [[nodiscard]] constexpr std::uint8_t  commandFlags() const noexcept { return commandFlagsValue; }
    [[nodiscard]] constexpr std::uint32_t commandCode() const noexcept { return commandCodeValue; }
    [[nodiscard]] constexpr std::uint32_t applicationId() const noexcept { return applicationIdValue; }
    [[nodiscard]] constexpr std::uint32_t hopByHopId() const noexcept { return hopByHopIdValue; }
    [[nodiscard]] constexpr std::uint32_t endToEndId() const noexcept { return endToEndIdValue; }

    [[nodiscard]] constexpr bool hasFlag(CommandFlag flag) const noexcept
    {
        return (commandFlagsValue & static_cast<std::uint8_t>(flag)) != 0;
    }

private:
    std::uint32_t commandCodeValue   = 0;
    std::uint32_t applicationIdValue = 0;
    std::uint32_t hopByHopIdValue    = 0;
    std::uint32_t endToEndIdValue    = 0;
    std::uint8_t  versionValue       = 0;
    std::uint8_t  commandFlagsValue  = 0;
};

}  // namespace fastdiam

#endif
