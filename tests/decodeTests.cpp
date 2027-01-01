// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helper writes header bytes.
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/codec/encode.hpp>
#include <fastdiam/codec/error.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/ula.hpp>
#include <fastdiam/dictionary/messages/ietf/any/errorAnswer.hpp>
#include <fastdiam/dictionary/messages/ietf/common/cea.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <vector>

namespace
{
constexpr std::uint32_t commandCode   = 0x00013CU;
constexpr std::uint32_t applicationId = 0x01020304U;
constexpr std::uint32_t hopByHop      = 0x11223344U;
constexpr std::uint32_t endToEnd      = 0x55667788U;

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

std::vector<std::byte> rawMessage(std::size_t size, std::uint8_t flags = 0x80U, std::uint8_t version = 1U)
{
    std::vector<std::byte> message(size, std::byte {});
    if (size < 20)
    {
        return message;
    }
    message[0] = static_cast<std::byte>(version);
    store24(std::span(message).subspan(1, 3), static_cast<std::uint32_t>(size));
    message[4] = static_cast<std::byte>(flags);
    store24(std::span(message).subspan(5, 3), commandCode);
    store32(std::span(message).subspan(8, 4), applicationId);
    store32(std::span(message).subspan(12, 4), hopByHop);
    store32(std::span(message).subspan(16, 4), endToEnd);
    return message;
}
}  // namespace

static_assert(std::derived_from<fastdiam::UnsupportedVersionError, fastdiam::Error>);
static_assert(std::derived_from<fastdiam::InvalidMessageLengthError, fastdiam::Error>);
static_assert(std::derived_from<fastdiam::InvalidHeaderFlagsError, fastdiam::Error>);

TEST(DecodeTests, All)
{
    const auto arena = yautils::allocators::Arena::create();
    if (not arena)
    {
        FAIL() << "legacy exit code " << 11;
    }
    const auto decode = [&arena](std::span<const std::byte> message)
    {
        return fastdiam::decodeDiamHeader(message, arena.get());
    };
    const auto valid  = rawMessage(20);
    auto       result = decode(valid);
    if (not result.hasValue())
    {
        FAIL() << "legacy exit code " << 1;
    }
    const auto& header = result.value();
    if (header.getVersion() != 1 or header.getCommandFlags() != 0x80U or header.getCommandCode() != commandCode or
        header.getApplicationId() != applicationId or header.getHopByHopId() != hopByHop or
        header.getEndToEndId() != endToEnd)
    {
        FAIL() << "legacy exit code " << 2;
    }

    auto badVersion    = rawMessage(20, 0x80U, 2U);
    auto versionResult = decode(badVersion);
    if (versionResult.hasValue())
    {
        FAIL() << "legacy exit code " << 3;
    }
    const auto& versionError = versionResult.error();
    if (versionError->getErrorCode() != fastdiam::ErrorCode::UnsupportedVersion or
        versionError->as<fastdiam::UnsupportedVersionError>() == nullptr or
        versionError->as<fastdiam::InvalidMessageLengthError>() != nullptr or versionError->getVersion() != 2)
    {
        FAIL() << "legacy exit code " << 4;
    }

    auto shortBuffer = rawMessage(24);
    store24(std::span(shortBuffer).subspan(1, 3), 20U);
    auto lengthResult = decode(shortBuffer);
    if (lengthResult.hasValue())
    {
        FAIL() << "legacy exit code " << 5;
    }
    auto* lengthError = lengthResult.error()->as<fastdiam::InvalidMessageLengthError>();
    if (lengthError == nullptr or lengthError->getDeclaredLength() != 20 or lengthError->getActualLength() != 24)
    {
        FAIL() << "legacy exit code " << 6;
    }

    auto misaligned       = rawMessage(21);
    auto misalignedResult = decode(misaligned);
    if (misalignedResult.hasValue() or misalignedResult.error()->as<fastdiam::InvalidMessageLengthError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 7;
    }

    auto requestWithError = decode(rawMessage(20, 0xA0U));
    if (requestWithError.hasValue() or requestWithError.error()->as<fastdiam::InvalidHeaderFlagsError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 8;
    }

    auto answerWithRetransmitted = decode(rawMessage(20, 0x10U));
    if (answerWithRetransmitted.hasValue() or
        answerWithRetransmitted.error()->as<fastdiam::InvalidHeaderFlagsError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 9;
    }

    auto reservedBits = decode(rawMessage(20, 0x8FU));
    if (not reservedBits.hasValue() or reservedBits.value().getCommandFlags() != 0x8FU)
    {
        FAIL() << "legacy exit code " << 10;
    }
}

static_assert(std::is_same_v<fastdiam::FailedAvpAvp::ValueType, fastdiam::OctetString>);
static_assert(std::is_same_v<fastdiam::QosParametersAvp::ValueType, fastdiam::OctetString>);

TEST(DecodeTests, FailedAvpRawOctetString)
{
    auto message = fastdiam::s6a::UpdateLocationAnswer::create(0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    message->sessionId        = fastdiam::UTF8String {"session"};
    message->authSessionState = fastdiam::AuthSessionState::NoStateMaintained;
    message->originHost       = fastdiam::DiameterIdentity {"hss.example.com"};
    message->originRealm      = fastdiam::DiameterIdentity {"example.com"};

    // A complete original AVP (Result-Code = 2001) stored as Failed-AVP raw payload.
    const std::array<std::byte, 12> originalAvp {std::byte {0x00},
                                                 std::byte {0x01},
                                                 std::byte {0x0C},
                                                 std::byte {0x40},
                                                 std::byte {0x00},
                                                 std::byte {0x00},
                                                 std::byte {0x00},
                                                 std::byte {0x0C},
                                                 std::byte {0x00},
                                                 std::byte {0x00},
                                                 std::byte {0x07},
                                                 std::byte {0xD1}};
    message->failedAvp = fastdiam::OctetString {std::span<const std::byte> {originalAvp}};

    const auto             size = fastdiam::encodedSize(*message);
    std::vector<std::byte> wire(size);
    ASSERT_EQ(fastdiam::encode(*message, wire), size);

    const auto decoded = fastdiam::decodeMessage<fastdiam::s6a::UpdateLocationAnswer>(wire);
    ASSERT_TRUE(not decoded.second);
    ASSERT_TRUE(decoded.first->failedAvp.exists());
    const auto payload = decoded.first->failedAvp->view();
    ASSERT_EQ(payload.size(), originalAvp.size());
    EXPECT_TRUE(std::equal(payload.begin(), payload.end(), originalAvp.begin()));
}

TEST(DecodeTests, GeneratedErrorAnswerRoundTrip)
{
    using Registry = fastdiam::MessageRegistry<fastdiam::any::ErrorAnswer>;
    auto message =
        fastdiam::any::ErrorAnswer::createWithApplicationIdAndCommandCode(0U, 257U, 0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    message->originHost         = fastdiam::DiameterIdentity {"hss.example.com"};
    message->originRealm        = fastdiam::DiameterIdentity {"example.com"};
    message->resultCode         = fastdiam::ResultCode::DiameterCommandUnsupported;
    message->errorMessage       = fastdiam::UTF8String {"bad request"};
    const auto             size = fastdiam::encodedSize(*message);
    std::vector<std::byte> wire(size);
    ASSERT_EQ(fastdiam::encode(*message, wire), size);
    auto decoded = fastdiam::decode<Registry>(wire);
    ASSERT_TRUE(not decoded.second);
    EXPECT_NE(decoded.first->as<fastdiam::any::ErrorAnswer>(), nullptr);
    EXPECT_TRUE(decoded.first->hasFlag(fastdiam::CommandFlag::Error));
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
