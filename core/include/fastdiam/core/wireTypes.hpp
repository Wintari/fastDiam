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
    constexpr explicit UTF8String(std::string_view valueValue) noexcept : value(valueValue) {}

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
    constexpr explicit DiameterIdentity(std::string_view valueValue) noexcept : value(valueValue) {}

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
    constexpr explicit DiameterURI(std::string_view valueValue) noexcept : value(valueValue) {}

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
    constexpr explicit IPFilterRule(std::string_view valueValue) noexcept : value(valueValue) {}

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
    constexpr explicit OctetString(std::span<const std::byte> valueValue) noexcept : value(valueValue) {}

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
    constexpr Address(AddressFamily familyValue, std::span<const std::byte> bytesValue) noexcept
        : bytesValue(bytesValue)
        , familyValue(familyValue)
    {
    }

    [[nodiscard]] constexpr AddressFamily              family() const noexcept { return familyValue; }
    [[nodiscard]] constexpr std::span<const std::byte> bytes() const noexcept { return bytesValue; }

private:
    std::span<const std::byte> bytesValue;
    AddressFamily              familyValue {};
};

class Time
{
public:
    constexpr Time() noexcept = default;
    constexpr explicit Time(std::uint32_t secondsSince1900Value) noexcept : secondsSince1900Value(secondsSince1900Value)
    {
    }

    [[nodiscard]] constexpr std::uint32_t secondsSince1900() const noexcept { return secondsSince1900Value; }

private:
    std::uint32_t secondsSince1900Value {};
};
}  // namespace fastdiam

#endif
