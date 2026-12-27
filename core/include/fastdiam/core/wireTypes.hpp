#ifndef FASTDIAM_CORE_WIRETYPES_HPP
#define FASTDIAM_CORE_WIRETYPES_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace fastdiam
{
struct UTF8String
{
    std::string_view value;

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }
};

struct DiameterIdentity
{
    std::string_view value;

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }
};

struct DiameterURI
{
    std::string_view value;

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }
};

struct IPFilterRule
{
    std::string_view value;

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }
};

struct OctetString
{
    std::span<const std::byte> value;

    [[nodiscard]] constexpr std::span<const std::byte> view() const noexcept { return value; }
    [[nodiscard]] constexpr bool                       empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t                size() const noexcept { return value.size(); }
    constexpr operator std::span<const std::byte>() const noexcept { return value; }
};

using Integer32  = std::int32_t;
using Integer64  = std::int64_t;
using Unsigned32 = std::uint32_t;
using Unsigned64 = std::uint64_t;
using Float32    = float;
using Float64    = double;

enum class AddressFamily : std::uint16_t  // NOLINT(performance-enum-size): wire AddressType is 16-bit
{
    Unknown = 0,
    Ipv4    = 1,
    Ipv6    = 2,
};

struct Address
{
    AddressFamily              family {};
    std::span<const std::byte> bytes;
};

struct Time
{
    std::uint32_t secondsSince1900 {};
};
}  // namespace fastdiam

#endif
