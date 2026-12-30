// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helper writes wire bytes.
#include <fastdiam/core/decoder/avpDecoder.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

#include <yautils/allocators/arena.hpp>

namespace
{
void store24(std::span<std::byte> bytes, std::uint32_t value) noexcept
{
    bytes[0] = static_cast<std::byte>((value >> 16U) & 0xFFU);
    bytes[1] = static_cast<std::byte>((value >> 8U) & 0xFFU);
    bytes[2] = static_cast<std::byte>(value & 0xFFU);
}

void store32(std::span<std::byte> bytes, std::uint32_t value) noexcept
{
    bytes[0] = static_cast<std::byte>((value >> 24U) & 0xFFU);
    bytes[1] = static_cast<std::byte>((value >> 16U) & 0xFFU);
    bytes[2] = static_cast<std::byte>((value >> 8U) & 0xFFU);
    bytes[3] = static_cast<std::byte>(value & 0xFFU);
}

std::vector<std::byte> makeAvp(std::span<const std::byte> value)
{
    const std::size_t      avpLength    = 8U + value.size();
    const std::size_t      paddedLength = (avpLength + 3U) & ~std::size_t {3U};
    std::vector<std::byte> bytes(paddedLength, std::byte {});
    store32(std::span(bytes).first(4), 0x00000100U);
    bytes[4] = std::byte {0x40};
    store24(std::span(bytes).subspan(5, 3), static_cast<std::uint32_t>(avpLength));
    for (std::size_t index = 0; index < value.size(); ++index)
    {
        bytes[8U + index] = value[index];
    }
    return bytes;
}

std::vector<std::byte> asBytes(std::string_view text)
{
    std::vector<std::byte> bytes(text.size(), std::byte {});
    std::ranges::transform(text, bytes.begin(), [](const char character) { return static_cast<std::byte>(character); });
    return bytes;
}

std::vector<std::byte> asBytes32(std::uint32_t value)
{
    std::vector<std::byte> bytes(4, std::byte {});
    store32(bytes, value);
    return bytes;
}

std::vector<std::byte> asBytes64(std::uint64_t value)
{
    std::vector<std::byte> bytes(8, std::byte {});
    for (std::size_t index = 0; index < 8; ++index)
    {
        bytes[index] = static_cast<std::byte>((value >> (56U - (8U * index))) & 0xFFU);
    }
    return bytes;
}

enum class TestEnum : std::uint32_t  // NOLINT(performance-enum-size): test enumerates a Diameter 32-bit enum
{
    One = 1,
    Two = 2,
};

using TestEnumAvp = fastdiam::Avp<123, 0, TestEnum, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;
static_assert(std::is_same_v<TestEnumAvp::UnderlyingType, std::uint32_t>);
}  // namespace

TEST(AvpValueDecoderTests, All)
{
    const fastdiam::DiamHeader header {};
    const auto                 arena = yautils::allocators::Arena::create();
    if (not arena)
    {
        FAIL() << "legacy exit code " << 1;
    }

    const auto parse = [&header, &arena](const std::vector<std::byte>& wire)
    {
        return fastdiam::decodeAvpFrameMeta(header, wire, arena.get());
    };

    {
        const auto wire  = makeAvp(asBytes64(0x0102030405060708ULL));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Unsigned64>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != 0x0102030405060708ULL)
        {
            FAIL() << "legacy exit code " << 20;
        }
    }

    {
        const auto wire  = makeAvp(asBytes64(std::bit_cast<std::uint64_t>(-2LL)));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Integer64>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != -2)
        {
            FAIL() << "legacy exit code " << 21;
        }
    }

    {
        const auto wire  = makeAvp(asBytes64(std::bit_cast<std::uint64_t>(2.5)));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Float64>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != 2.5)
        {
            FAIL() << "legacy exit code " << 22;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(0x01020304U));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Unsigned32>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != 0x01020304U)
        {
            FAIL() << "legacy exit code " << 2;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(std::bit_cast<std::uint32_t>(-2)));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Integer32>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != -2)
        {
            FAIL() << "legacy exit code " << 3;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(std::bit_cast<std::uint32_t>(1.5F)));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Float32>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value() != 1.5F)
        {
            FAIL() << "legacy exit code " << 4;
        }
    }

    {
        auto       wire = makeAvp(asBytes("hello"));
        const auto avp  = parse(wire);
        const auto text = fastdiam::decodeAvpValue<fastdiam::UTF8String>(header, avp.value(), arena.get());
        wire[8]         = std::byte {'X'};
        if (not text.hasValue() or text.value().view() != "Xello")
        {
            FAIL() << "legacy exit code " << 5;
        }
    }
    {
        const auto wire = makeAvp(asBytes32(7U));
        const auto avp  = parse(wire);
        const auto text = fastdiam::decodeAvpValue<fastdiam::DiameterIdentity>(header, avp.value(), arena.get());
        if (not text.hasValue() or text.value().view().size() != 4)
        {
            FAIL() << "legacy exit code " << 6;
        }
    }

    {
        const std::vector<std::byte> octets {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
        const auto                   wire = makeAvp(octets);
        const auto                   avp  = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::OctetString>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value().view().size() != 4)
        {
            FAIL() << "legacy exit code " << 7;
        }
    }

    {
        std::vector<std::byte> bytes {
            std::byte {0},
            std::byte {1},
            std::byte {10},
            std::byte {1},
            std::byte {0},
            std::byte {1},
        };
        const auto wire  = makeAvp(bytes);
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Address>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value().getFamily() != fastdiam::AddressFamily::Ipv4 or
            value.value().getBytes().size() != 4)
        {
            FAIL() << "legacy exit code " << 8;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(123U));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Time>(header, avp.value(), arena.get());
        if (not value.hasValue() or value.value().getSecondsSince1900() != 123U)
        {
            FAIL() << "legacy exit code " << 9;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(999U));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<TestEnum>(header, avp.value(), arena.get());
        if (not value.hasValue() or static_cast<std::uint32_t>(value.value()) != 999U)
        {
            FAIL() << "legacy exit code " << 10;
        }
    }

    {
        const auto wire  = makeAvp(asBytes32(1U));
        const auto avp   = parse(wire);
        const auto value = fastdiam::decodeAvpValue<fastdiam::Unsigned64>(header, avp.value(), arena.get());
        if (value.hasValue() or value.error()->as<fastdiam::InvalidAvpValueError>() == nullptr)
        {
            FAIL() << "legacy exit code " << 11;
        }
    }

    TestEnumAvp enumAvp {};
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): unknown values must survive
    const auto unknownValue = static_cast<TestEnum>(999U);
    ASSERT_TRUE(enumAvp.set(unknownValue));
    if (static_cast<std::uint32_t>(enumAvp.get()) != 999U)
    {
        FAIL() << "legacy exit code " << 23;
    }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
