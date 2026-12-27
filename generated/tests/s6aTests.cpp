// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): the test inspects raw wire offsets after validating them.
#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/encode.hpp>
#include <fastdiam/messages/3gpp/ts29272/ula.hpp>
#include <fastdiam/messages/3gpp/ts29272/ulr.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace
{
using S6aRegistry = fastdiam::MessageRegistry<fastdiam::Ula, fastdiam::Ulr>;

std::vector<std::byte> fromHex(std::string_view hex)
{
    auto digit = [](char value) -> std::uint8_t
    {
        if (value >= '0' and value <= '9')
        {
            return static_cast<std::uint8_t>(value - '0');
        }
        if (value >= 'A' and value <= 'F')
        {
            return static_cast<std::uint8_t>(value - 'A' + 10);
        }
        return 0;
    };
    std::vector<std::byte> result;
    result.reserve(hex.size() / 2);
    for (std::size_t index = 0; index + 1 < hex.size(); index += 2)
    {
        const auto high     = digit(hex[index]);
        const auto low      = digit(hex[index + 1]);
        const auto combined = (static_cast<std::uint32_t>(high) << 4U) | static_cast<std::uint32_t>(low);
        result.push_back(static_cast<std::byte>(combined));
    }
    return result;
}

constexpr auto ulrHex = "010000B4C000013C010000230102030405060708000001074000000E736573732D310000000001154000000C000000"
                        "0100000108400000136873732E6578616D706C650000000128400000136578616D706C652E6F7267000000011B4000"
                        "00136578616D706C652E6F726700000000014000001875736572406578616D706C652E6F726700000408C000001000"
                        "0028AF000003EC0000057DC0000010000028AF000000010000057FC000000F000028AF00F11000";

constexpr auto ulaHex = "010000744000013C010000230102030405060708000001074000000E736573732D3100000000010C4000000C000007"
                        "D1000001154000000C0000000100000108400000136873732E6578616D706C650000000128400000136578616D706C"
                        "652E6F7267000000057EC0000010000028AF00000001";

// Re-encoded by openDiameter 1.0.7-i after parsing our ULA; AVP order differs (Auth before Result).
constexpr auto openDiameterUlaHex =
    "010000744000013C010000230102030405060708000001074000000E736573732D310000000001154000000C000000010000"
    "0108400000136873732E6578616D706C650000000128400000136578616D706C652E6F7267000000010C4000000C000007D1"
    "0000057EC0000010000028AF00000001";

constexpr std::array visitedPlmn {std::byte {0x00}, std::byte {0xF1}, std::byte {0x10}};
constexpr std::array sgsnNumber {std::byte {0x00}, std::byte {0xF1}, std::byte {0x10}, std::byte {0x20}};

}  // namespace

TEST(S6aTests, All)
{
    auto ulrBytes = fromHex(ulrHex);
    auto decoded  = fastdiam::decode<S6aRegistry>(ulrBytes);
    if (not decoded.hasValue())
    {
        FAIL() << "legacy exit code " << 1;
    }
    auto* ulr = decoded.value()->as<fastdiam::Ulr>();
    if (ulr == nullptr)
    {
        FAIL() << "legacy exit code " << 2;
    }
    if (ulr->sessionId.get().view() != "sess-1" or
        ulr->authSessionState.get() != static_cast<fastdiam::AuthSessionStateEnum>(1) or
        ulr->originHost.get().view() != "hss.example" or ulr->originRealm.get().view() != "example.org" or
        ulr->destinationRealm.get().view() != "example.org" or ulr->userName.get().view() != "user@example.org" or
        ulr->ratType.get() != static_cast<fastdiam::RatTypeEnum>(1004) or ulr->ulrFlags.get() != 1U or
        not std::ranges::equal(ulr->visitedPlmnId.get().view(), std::span {visitedPlmn}) or
        ulr->destinationHost.exists() or ulr->vendorSpecificApplicationId.exists())
    {
        FAIL() << "legacy exit code " << 3;
    }
    std::vector<std::byte> reencodedUlr(fastdiam::encodedSize(*ulr));
    if (fastdiam::encode(*ulr, reencodedUlr) != reencodedUlr.size() or reencodedUlr != ulrBytes)
    {
        FAIL() << "legacy exit code " << 4;
    }

    auto ulaBytes  = fromHex(ulaHex);
    auto ulaResult = fastdiam::decode<S6aRegistry>(ulaBytes);
    if (not ulaResult.hasValue())
    {
        FAIL() << "legacy exit code " << 5;
    }
    auto* ula = ulaResult.value()->as<fastdiam::Ula>();
    if (ula == nullptr or not ula->resultCode.exists() or *ula->resultCode.value() != 2001U or
        not ula->ulaFlags.exists() or *ula->ulaFlags.value() != 1U)
    {
        FAIL() << "legacy exit code " << 6;
    }
    std::vector<std::byte> reencodedUla(fastdiam::encodedSize(*ula));
    if (fastdiam::encode(*ula, reencodedUla) != reencodedUla.size() or reencodedUla != ulaBytes)
    {
        FAIL() << "legacy exit code " << 7;
    }

    auto openDiameterUla       = fromHex(openDiameterUlaHex);
    auto openDiameterUlaResult = fastdiam::decode<S6aRegistry>(openDiameterUla);
    if (not openDiameterUlaResult.hasValue())
    {
        FAIL() << "legacy exit code " << 22;
    }
    auto* openDiameterDecoded = openDiameterUlaResult.value()->as<fastdiam::Ula>();
    if (openDiameterDecoded == nullptr or not openDiameterDecoded->resultCode.exists() or
        *openDiameterDecoded->resultCode.value() != 2001U or not openDiameterDecoded->ulaFlags.exists() or
        *openDiameterDecoded->ulaFlags.value() != 1U)
    {
        FAIL() << "legacy exit code " << 23;
    }

    auto made = fastdiam::Ulr::create(0x11223344U, 0x55667788U);
    if (not made)
    {
        FAIL() << "legacy exit code " << 8;
    }
    ASSERT_TRUE(made->sessionId.set(fastdiam::UTF8String {"sess-2"}));
    ASSERT_TRUE(made->authSessionState.set(static_cast<fastdiam::AuthSessionStateEnum>(1)));
    ASSERT_TRUE(made->originHost.set(fastdiam::DiameterIdentity {"hss.example"}));
    ASSERT_TRUE(made->originRealm.set(fastdiam::DiameterIdentity {"example.org"}));
    ASSERT_TRUE(made->destinationRealm.set(fastdiam::DiameterIdentity {"example.org"}));
    ASSERT_TRUE(made->userName.set(fastdiam::UTF8String {"user@example.org"}));
    ASSERT_TRUE(made->ratType.set(static_cast<fastdiam::RatTypeEnum>(1004)));
    ASSERT_TRUE(made->ulrFlags.set(1U));
    ASSERT_TRUE(made->visitedPlmnId.set(fastdiam::OctetString {visitedPlmn}));
    made->destinationHost.markPresent();
    ASSERT_TRUE(made->destinationHost.set(fastdiam::DiameterIdentity {"host.example"}));
    made->sgsnNumber.markPresent();
    ASSERT_TRUE(made->sgsnNumber.set(fastdiam::OctetString {sgsnNumber}));
    auto* vendorSpecific = made->vendorSpecificApplicationId.operator->();
    if (vendorSpecific == nullptr)
    {
        FAIL() << "legacy exit code " << 9;
    }
    ASSERT_TRUE(vendorSpecific->vendorId.set(10415U));
    auto* proxy = made->proxyInfo.emplaceBack();
    if (proxy == nullptr)
    {
        FAIL() << "legacy exit code " << 10;
    }
    ASSERT_TRUE((*proxy)->proxyHost.set(fastdiam::DiameterIdentity {"proxy.example"}));
    ASSERT_TRUE((*proxy)->proxyState.set(fastdiam::OctetString {sgsnNumber}));
    auto* route = made->routeRecord.emplaceBack();
    if (route == nullptr)
    {
        FAIL() << "legacy exit code " << 11;
    }
    route->set(fastdiam::DiameterIdentity {"router.example"});
    std::vector<std::byte> madeWire(fastdiam::encodedSize(*made));
    const auto             madeSize = fastdiam::encode(*made, madeWire);
    if (madeSize != madeWire.size())
    {
        FAIL() << "legacy exit code " << 16;
    }
    auto madeResult = fastdiam::decode<S6aRegistry>(madeWire);
    if (not madeResult.hasValue())
    {
        FAIL() << "legacy exit code " << 12;
    }
    auto* madeDecoded = madeResult.value()->as<fastdiam::Ulr>();
    if (madeDecoded == nullptr or not madeDecoded->destinationHost.exists() or
        madeDecoded->destinationHost.value()->view() != "host.example" or not madeDecoded->sgsnNumber.exists() or
        not std::ranges::equal(madeDecoded->sgsnNumber.value()->view(), std::span {sgsnNumber}) or
        not madeDecoded->vendorSpecificApplicationId.exists() or
        madeDecoded->vendorSpecificApplicationId->vendorId.get() != 10415U or madeDecoded->proxyInfo.size() != 1 or
        (*madeDecoded->proxyInfo.front())->proxyHost.get().view() != "proxy.example" or
        madeDecoded->routeRecord.size() != 1 or madeDecoded->routeRecord.front()->get().view() != "router.example")
    {
        FAIL() << "legacy exit code " << 13;
    }

    auto badFlags    = ulrBytes;
    badFlags[24]     = std::byte {0x00};
    auto invalidFlag = fastdiam::decode<S6aRegistry>(badFlags);
    if (invalidFlag.hasValue() or invalidFlag.error()->as<fastdiam::InvalidAvpFlagsError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 17;
    }

    auto unknownWire = ulrBytes;
    unknownWire[5]   = std::byte {0x00};
    unknownWire[6]   = std::byte {0x01};
    unknownWire[7]   = std::byte {0x3D};
    auto unknown     = fastdiam::decode<S6aRegistry>(unknownWire);
    if (unknown.hasValue() or unknown.error()->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 14;
    }
    auto truncated = std::vector(ulrBytes.begin(), ulrBytes.end() - 1);
    auto bad       = fastdiam::decode<S6aRegistry>(truncated);
    if (bad.hasValue())
    {
        FAIL() << "legacy exit code " << 15;
    }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
