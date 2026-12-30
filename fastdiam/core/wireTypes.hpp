#ifndef FASTDIAM_CORE_WIRETYPES_HPP
#define FASTDIAM_CORE_WIRETYPES_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace fastdiam
{
enum class AvpFlag : std::uint8_t
{
    None      = 0x00U,
    Vendor    = 0x80U,
    Mandatory = 0x40U,
    Protected = 0x20U,
};

[[nodiscard]] constexpr AvpFlag operator|(AvpFlag left, AvpFlag right) noexcept
{
    return static_cast<AvpFlag>(static_cast<std::uint8_t>(left) | static_cast<std::uint8_t>(right));
}

struct StringValueTag
{
};

struct OctetStringValueTag
{
};

class UTF8String : public StringValueTag
{
public:
    constexpr UTF8String() noexcept = default;
    constexpr UTF8String(std::string_view value) noexcept : value(value) {}

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }

private:
    std::string_view value;
};

class DiameterIdentity : public StringValueTag
{
public:
    constexpr DiameterIdentity() noexcept = default;
    constexpr DiameterIdentity(std::string_view value) noexcept : value(value) {}

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }

private:
    std::string_view value;
};

class DiameterURI : public StringValueTag
{
public:
    constexpr DiameterURI() noexcept = default;
    constexpr DiameterURI(std::string_view value) noexcept : value(value) {}

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }

private:
    std::string_view value;
};

class IPFilterRule : public StringValueTag
{
public:
    constexpr IPFilterRule() noexcept = default;
    constexpr IPFilterRule(std::string_view value) noexcept : value(value) {}

    [[nodiscard]] constexpr std::string_view view() const noexcept { return value; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t      size() const noexcept { return value.size(); }
    constexpr                                operator std::string_view() const noexcept { return value; }

private:
    std::string_view value;
};

class OctetString : public OctetStringValueTag
{
public:
    constexpr OctetString() noexcept = default;
    constexpr OctetString(std::span<const std::byte> value) noexcept : value(value) {}

    [[nodiscard]] constexpr std::span<const std::byte> view() const noexcept { return value; }
    [[nodiscard]] constexpr bool                       empty() const noexcept { return value.empty(); }
    [[nodiscard]] constexpr std::size_t                size() const noexcept { return value.size(); }
    constexpr operator std::span<const std::byte>() const noexcept { return value; }

private:
    std::span<const std::byte> value;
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

class Address
{
public:
    constexpr Address() noexcept = default;
    constexpr Address(AddressFamily family, std::span<const std::byte> bytes) noexcept : bytes(bytes), family(family) {}

    [[nodiscard]] constexpr AddressFamily              getFamily() const noexcept { return family; }
    [[nodiscard]] constexpr std::span<const std::byte> getBytes() const noexcept { return bytes; }

private:
    std::span<const std::byte> bytes;
    AddressFamily              family {};
};

class Time
{
public:
    constexpr Time() noexcept = default;
    constexpr Time(std::uint32_t secondsSince1900) noexcept : secondsSince1900(secondsSince1900) {}

    [[nodiscard]] constexpr std::uint32_t getSecondsSince1900() const noexcept { return secondsSince1900; }

private:
    std::uint32_t secondsSince1900 {};
};
}  // namespace fastdiam

#endif
