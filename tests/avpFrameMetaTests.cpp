// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helper builds wire bytes.
#include <fastdiam/codec/decoder/avpFrameMeta.hpp>
#include <fastdiam/codec/error.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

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

std::vector<std::byte> makeAvp(std::uint32_t              code,
                               std::uint8_t               flags,
                               std::uint32_t              vendor,
                               std::span<const std::byte> value)
{
    const bool             hasVendor    = (flags & 0x80U) != 0;
    const std::size_t      headerSize   = hasVendor ? 12U : 8U;
    const std::size_t      avpLength    = headerSize + value.size();
    const std::size_t      paddedLength = (avpLength + 3U) & ~std::size_t {3U};
    std::vector<std::byte> bytes(paddedLength, std::byte {});
    store32(std::span(bytes).first(4), code);
    bytes[4] = static_cast<std::byte>(flags);
    store24(std::span(bytes).subspan(5, 3), static_cast<std::uint32_t>(avpLength));
    if (hasVendor)
    {
        store32(std::span(bytes).subspan(8, 4), vendor);
    }
    std::ranges::copy(value, bytes.begin() + static_cast<std::ptrdiff_t>(headerSize));
    return bytes;
}
}  // namespace

TEST(AvpFrameMetaTests, All)
{
    const auto arena = yautils::allocators::Arena::create();
    if (not arena)
    {
        FAIL() << "legacy exit code " << 10;
    }
    const auto decode =
        [&arena](const fastdiam::DiamHeader& header, std::span<const std::byte> bytes, std::size_t offset = 0)
    {
        return fastdiam::decodeAvpFrameMeta(header, bytes, arena.get(), offset);
    };
    const fastdiam::DiamHeader header {};

    const std::vector<std::byte> value4 {std::byte {0xAA}, std::byte {0xBB}, std::byte {0xCC}, std::byte {0xDD}};
    const auto                   noVendor       = makeAvp(0x0010U, 0x40U, 0, value4);
    const auto                   parsedNoVendor = decode(header, noVendor);
    if (not parsedNoVendor.hasValue())
    {
        FAIL() << "legacy exit code " << 1;
    }
    const auto& avp = parsedNoVendor.value();
    if (avp.getCode() != 0x0010U or avp.getVendor() != 0 or avp.getFlags() != 0x40U or avp.getLength() != 12 or
        avp.getPaddedLength() != 12 or not avp.hasFlag(fastdiam::AvpFlag::Mandatory) or
        avp.hasFlag(fastdiam::AvpFlag::Vendor) or
        not std::equal(avp.value().begin(), avp.value().end(), value4.begin()))
    {
        FAIL() << "legacy exit code " << 2;
    }

    const std::vector<std::byte> value5 {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}, std::byte {5}};
    const auto                   withVendor       = makeAvp(0x123456U, 0xC0U, 10415U, value5);
    const auto                   parsedWithVendor = decode(header, withVendor, 25);
    if (not parsedWithVendor.hasValue())
    {
        FAIL() << "legacy exit code " << 3;
    }
    const auto& vendorAvp = parsedWithVendor.value();
    if (vendorAvp.getCode() != 0x123456U or vendorAvp.getVendor() != 10415U or vendorAvp.getLength() != 17 or
        vendorAvp.getPaddedLength() != 20 or vendorAvp.value().size() != 5 or vendorAvp.getOffset() != 25 or
        not vendorAvp.hasFlag(fastdiam::AvpFlag::Vendor) or
        not std::equal(vendorAvp.value().begin(), vendorAvp.value().end(), value5.begin()))
    {
        FAIL() << "legacy exit code " << 4;
    }

    const auto reservedBits = decode(header, makeAvp(1U, 0x4FU, 0, value4));
    if (not reservedBits.hasValue() or reservedBits.value().getFlags() != 0x4FU)
    {
        FAIL() << "legacy exit code " << 5;
    }

    const std::vector<std::byte> tooShort(7, std::byte {});
    const auto                   shortResult = decode(header, tooShort);
    if (shortResult.hasValue())
    {
        FAIL() << "legacy exit code " << 6;
    }
    auto* shortError = shortResult.error()->as<fastdiam::InvalidAvpLengthError>();
    if (shortError == nullptr or shortError->getAvp().getAvailableBytes() != 7)
    {
        FAIL() << "legacy exit code " << 7;
    }

    auto invalidLength = makeAvp(1U, 0x40U, 0, value4);
    store24(std::span(invalidLength).subspan(5, 3), 7U);
    const auto badLengthResult = decode(header, invalidLength);
    if (badLengthResult.hasValue() or badLengthResult.error()->as<fastdiam::InvalidAvpLengthError>() == nullptr or
        badLengthResult.error()->as<fastdiam::InvalidAvpLengthError>()->getAvp().getDeclaredLength() != 7)
    {
        FAIL() << "legacy exit code " << 8;
    }

    auto tooLarge = makeAvp(1U, 0x40U, 0, value4);
    store24(std::span(tooLarge).subspan(5, 3), 17U);
    const auto tooLargeResult = decode(header, tooLarge);
    if (tooLargeResult.hasValue() or tooLargeResult.error()->as<fastdiam::InvalidAvpLengthError>() == nullptr or
        tooLargeResult.error()->as<fastdiam::InvalidAvpLengthError>()->getAvp().getDeclaredLength() != 17 or
        tooLargeResult.error()->as<fastdiam::InvalidAvpLengthError>()->getAvp().getAvailableBytes() != 12)
    {
        FAIL() << "legacy exit code " << 9;
    }

    auto invalidVendorLength = makeAvp(0x123456U, 0xC0U, 10415U, value5);
    store24(std::span(invalidVendorLength).subspan(5, 3), 11U);
    const auto vendorLengthResult = decode(header, invalidVendorLength);
    if (vendorLengthResult.hasValue())
    {
        FAIL() << "legacy exit code " << 11;
    }
    auto* vendorLengthError = vendorLengthResult.error()->as<fastdiam::InvalidAvpLengthError>();
    if (vendorLengthError == nullptr or vendorLengthError->getAvp().getKey().getCode() != 0x123456U or
        vendorLengthError->getAvp().getKey().getVendor() != 10415U or
        vendorLengthError->getAvp().getDeclaredLength() != 11U)
    {
        FAIL() << "legacy exit code " << 12;
    }
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
