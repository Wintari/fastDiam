// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helper writes header bytes.
#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/error.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <vector>

namespace
{
constexpr std::uint32_t commandCodeValue   = 0x00013CU;
constexpr std::uint32_t applicationIdValue = 0x01020304U;
constexpr std::uint32_t hopByHopValue      = 0x11223344U;
constexpr std::uint32_t endToEndValue      = 0x55667788U;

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

std::vector<std::byte> makeMessage(std::size_t size, std::uint8_t flags = 0x80U, std::uint8_t version = 1U)
{
    std::vector<std::byte> message(size, std::byte {});
    if (size < 20)
    {
        return message;
    }
    message[0] = static_cast<std::byte>(version);
    store24(std::span(message).subspan(1, 3), static_cast<std::uint32_t>(size));
    message[4] = static_cast<std::byte>(flags);
    store24(std::span(message).subspan(5, 3), commandCodeValue);
    store32(std::span(message).subspan(8, 4), applicationIdValue);
    store32(std::span(message).subspan(12, 4), hopByHopValue);
    store32(std::span(message).subspan(16, 4), endToEndValue);
    return message;
}
}  // namespace

static_assert(std::same_as<fastdiam::DecodeError, yautils::intrusive::Ptr<fastdiam::Error>>);
static_assert(std::derived_from<fastdiam::UnsupportedVersionError, fastdiam::Error>);
static_assert(std::derived_from<fastdiam::InvalidMessageLengthError, fastdiam::Error>);
static_assert(std::derived_from<fastdiam::InvalidHeaderFlagsError, fastdiam::Error>);
static_assert(std::is_const_v<decltype(fastdiam::DiamHeader::version)>);
static_assert(std::is_const_v<decltype(fastdiam::DiamHeader::commandFlags)>);
static_assert(std::is_const_v<decltype(fastdiam::DiamHeader::applicationId)>);

int main()
{
    const auto valid  = makeMessage(20);
    auto       result = fastdiam::decodeDiamHeader(valid);
    if (not result.hasValue())
    {
        return 1;
    }
    const auto& header = result.value();
    if (header.version != 1 or header.commandFlags != 0x80U or header.commandCode != commandCodeValue or
        header.applicationId != applicationIdValue or header.hopByHopId != hopByHopValue or
        header.endToEndId != endToEndValue)
    {
        return 2;
    }

    auto badVersion    = makeMessage(20, 0x80U, 2U);
    auto versionResult = fastdiam::decodeDiamHeader(badVersion);
    if (versionResult.hasValue())
    {
        return 3;
    }
    const auto& versionError = versionResult.error();
    if (versionError->errorCode != fastdiam::ErrorCode::UnsupportedVersion or
        versionError->as<fastdiam::UnsupportedVersionError>() == nullptr or
        versionError->as<fastdiam::InvalidMessageLengthError>() != nullptr or versionError->version != 2)
    {
        return 4;
    }

    auto shortBuffer = makeMessage(24);
    store24(std::span(shortBuffer).subspan(1, 3), 20U);
    auto lengthResult = fastdiam::decodeDiamHeader(shortBuffer);
    if (lengthResult.hasValue())
    {
        return 5;
    }
    auto* lengthError = lengthResult.error()->as<fastdiam::InvalidMessageLengthError>();
    if (lengthError == nullptr or lengthError->declaredLength != 20 or lengthError->actualLength != 24)
    {
        return 6;
    }

    auto misaligned       = makeMessage(21);
    auto misalignedResult = fastdiam::decodeDiamHeader(misaligned);
    if (misalignedResult.hasValue() or misalignedResult.error()->as<fastdiam::InvalidMessageLengthError>() == nullptr)
    {
        return 7;
    }

    auto requestWithError = fastdiam::decodeDiamHeader(makeMessage(20, 0xA0U));
    if (requestWithError.hasValue() or requestWithError.error()->as<fastdiam::InvalidHeaderFlagsError>() == nullptr)
    {
        return 8;
    }

    auto answerWithRetransmitted = fastdiam::decodeDiamHeader(makeMessage(20, 0x10U));
    if (answerWithRetransmitted.hasValue() or
        answerWithRetransmitted.error()->as<fastdiam::InvalidHeaderFlagsError>() == nullptr)
    {
        return 9;
    }

    auto reservedBits = fastdiam::decodeDiamHeader(makeMessage(20, 0x8FU));
    if (not reservedBits.hasValue() or reservedBits.value().commandFlags != 0x8FU)
    {
        return 10;
    }

    return 0;
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
