#include <fastdiam/core/wireTypes.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

static_assert(std::is_aggregate_v<fastdiam::UTF8String>);
static_assert(std::is_aggregate_v<fastdiam::DiameterIdentity>);
static_assert(std::is_aggregate_v<fastdiam::DiameterURI>);
static_assert(std::is_aggregate_v<fastdiam::IPFilterRule>);
static_assert(std::is_aggregate_v<fastdiam::OctetString>);
static_assert(not std::is_same_v<fastdiam::UTF8String, fastdiam::DiameterIdentity>);
static_assert(not std::is_same_v<fastdiam::DiameterIdentity, fastdiam::DiameterURI>);
static_assert(not std::is_same_v<fastdiam::DiameterURI, fastdiam::IPFilterRule>);
static_assert(not std::is_same_v<fastdiam::UTF8String, std::string_view>);
static_assert(std::is_convertible_v<const fastdiam::UTF8String&, std::string_view>);
static_assert(std::is_convertible_v<const fastdiam::OctetString&, std::span<const std::byte>>);
static_assert(sizeof(fastdiam::UTF8String) == sizeof(std::string_view));
static_assert(sizeof(fastdiam::OctetString) == sizeof(std::span<const std::byte>));
static_assert(sizeof(fastdiam::Integer32) == 4);
static_assert(sizeof(fastdiam::Integer64) == 8);
static_assert(sizeof(fastdiam::Unsigned32) == 4);
static_assert(sizeof(fastdiam::Unsigned64) == 8);
static_assert(sizeof(fastdiam::Float32) == 4);
static_assert(sizeof(fastdiam::Float64) == 8);
static_assert(static_cast<std::uint16_t>(fastdiam::AddressFamily::Ipv4) == 1);
static_assert(static_cast<std::uint16_t>(fastdiam::AddressFamily::Ipv6) == 2);

int main()
{
    constexpr std::byte     addressBytes[] {std::byte {0x7f}, std::byte {0x00}, std::byte {0x00}, std::byte {0x01}};
    const fastdiam::Address address {.family = fastdiam::AddressFamily::Ipv4, .bytes = addressBytes};
    if (address.family != fastdiam::AddressFamily::Ipv4 or address.bytes.size() != 4)
    {
        return 1;
    }

    const fastdiam::Time time {std::uint32_t {1234}};
    if (time.secondsSince1900 != 1234)
    {
        return 1;
    }

    const fastdiam::UTF8String identity {.value = "node.example"};
    const std::string_view     identityView = identity;
    if (identity.view() != "node.example" or identityView != "node.example" or identity.empty())
    {
        return 1;
    }

    const fastdiam::OctetString octets {.value = addressBytes};
    if (octets.size() != 4 or octets.view().size() != 4)
    {
        return 1;
    }
    return 0;
}
