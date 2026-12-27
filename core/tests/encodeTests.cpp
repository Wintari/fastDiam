// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test checks raw wire offsets after its own size assertions.
#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/encode.hpp>
#include <yautils/allocators/blockAllocator.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace
{
constexpr std::uint32_t applicationIdValue = 16777251U;
constexpr std::uint32_t commandCodeValue   = 316U;

struct NestedData
{
    fastdiam::Required<fastdiam::Avp<21, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        value;
    fastdiam::Optional<fastdiam::Avp<22, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        text;
};

struct TestData
{
    fastdiam::Required<fastdiam::Avp<11, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>> id;
    fastdiam::Optional<fastdiam::Avp<12, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        name;
    fastdiam::Required<fastdiam::Avp<13, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        label;
    fastdiam::
        Repeated<fastdiam::Avp<14, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>, 0, 3>
                                                                                                           numbers;
    fastdiam::Optional<fastdiam::Avp<15, 0, NestedData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>> nested;
    fastdiam::Required<fastdiam::Avp<16, 0, fastdiam::Address, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
                                                                                                               address;
    fastdiam::Required<fastdiam::Avp<17, 0, fastdiam::Time, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>> time;
};

struct OtherData
{
    fastdiam::Required<fastdiam::Avp<31, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        value;
};

struct MustNotData
{
    fastdiam::Required<
        fastdiam::Avp<51, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::Mandatory>>
        value;
};

struct FlaggedData
{
    fastdiam::Required<fastdiam::Avp<41,
                                     0,
                                     fastdiam::Unsigned32,
                                     fastdiam::AvpFlag::Mandatory | fastdiam::AvpFlag::Protected,
                                     fastdiam::AvpFlag::Mandatory | fastdiam::AvpFlag::Protected>>
        value;
};
struct RequiredGroupLeafData
{
    fastdiam::Required<fastdiam::Avp<61, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        value;
};

using RequiredGroupLeafAvp =
    fastdiam::Avp<60, 0, RequiredGroupLeafData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

struct RequiredGroupData
{
    fastdiam::Required<RequiredGroupLeafAvp> leaf;
};

using RequiredGroupAvp = fastdiam::Avp<59, 0, RequiredGroupData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

struct RequiredGroupedMessageData
{
    fastdiam::Required<RequiredGroupAvp> group;
};

struct OptionalGroupedMessageData
{
    fastdiam::Optional<RequiredGroupAvp> group;
};
}  // namespace

using TestMessage  = fastdiam::Message<TestData, applicationIdValue, commandCodeValue, fastdiam::MessageType::Request>;
using OtherMessage = fastdiam::Message<OtherData, applicationIdValue, 317U, fastdiam::MessageType::Answer>;
using FlaggedMessage = fastdiam::Message<FlaggedData, applicationIdValue, 318U, fastdiam::MessageType::Request>;
using MustNotMessage = fastdiam::Message<MustNotData, applicationIdValue, 319U, fastdiam::MessageType::Request>;
using TestRegistry   = fastdiam::MessageRegistry<TestMessage, OtherMessage, MustNotMessage>;
using RequiredGroupedMessage =
    fastdiam::Message<RequiredGroupedMessageData, applicationIdValue, 320U, fastdiam::MessageType::Request>;
using OptionalGroupedMessage =
    fastdiam::Message<OptionalGroupedMessageData, applicationIdValue, 321U, fastdiam::MessageType::Request>;

static_assert(fastdiam::AvpSchema<TestData>::fields[0].flags == 0);
static_assert(fastdiam::AvpSchema<FlaggedData>::fields[0].flags == 0x60U);
static_assert(fastdiam::AvpSchema<FlaggedData>::fields[0].flagsMask == 0x60U);
static_assert(fastdiam::AvpSchema<MustNotData>::fields[0].flags == 0U);
static_assert(fastdiam::AvpSchema<MustNotData>::fields[0].flagsMask == 0x40U);

constexpr std::byte addressBytes[] {std::byte {0x7F}, std::byte {0x00}, std::byte {0x00}, std::byte {0x01}};

void store24(std::span<std::byte> bytes, std::uint32_t value) noexcept
{
    bytes[0] = static_cast<std::byte>((value >> 16U) & 0xFFU);
    bytes[1] = static_cast<std::byte>((value >> 8U) & 0xFFU);
    bytes[2] = static_cast<std::byte>(value & 0xFFU);
}

std::uint32_t load24(std::span<const std::byte> bytes) noexcept
{
    return (std::to_integer<std::uint32_t>(bytes[0]) << 16U) | (std::to_integer<std::uint32_t>(bytes[1]) << 8U) |
           std::to_integer<std::uint32_t>(bytes[2]);
}

int main()
{
    auto message = fastdiam::makeMessage<TestMessage>(0x11223344U, 0x55667788U);
    if (not message)
    {
        return 1;
    }
    message->id.set(7U);
    message->label.set(fastdiam::UTF8String {"hello"});
    auto* first  = message->numbers.emplaceBack();
    auto* second = message->numbers.emplaceBack();
    if (first == nullptr or second == nullptr)
    {
        return 2;
    }
    first->set(1U);
    second->set(2U);
    auto* nested = message->nested.operator->();
    if (nested == nullptr)
    {
        return 3;
    }
    nested->value.set(42U);
    message->address.set(fastdiam::Address {fastdiam::AddressFamily::Ipv4, addressBytes});
    message->time.set(fastdiam::Time {1234U});

    const auto             total = fastdiam::encodedSize(*message);
    std::vector<std::byte> wire(total, std::byte {});
    if (fastdiam::encode(*message, wire) != total)
    {
        return 4;
    }
    if (std::to_integer<std::uint8_t>(wire[0]) != 1U or load24(std::span(wire).subspan(1, 3)) != total or
        load24(std::span(wire).subspan(5, 3)) != commandCodeValue)
    {
        return 5;
    }

    auto decoded = fastdiam::decodeTypedMessage<TestMessage>(wire);
    if (not decoded.hasValue())
    {
        return 6;
    }
    const auto& result = decoded.value();
    if (result->id.get() != 7U or result->label.get().view() != "hello" or result->name.exists() or
        result->numbers.size() != 2U or result->numbers.front()->get() != 1U or not result->nested.exists() or
        result->nested->value.get() != 42U or result->address.get().family() != fastdiam::AddressFamily::Ipv4 or
        result->address.get().bytes().size() != 4U or result->time.get().secondsSince1900() != 1234U)
    {
        return 7;
    }
    if (fastdiam::encodedSize(*result) != total)
    {
        return 8;
    }

    auto routed = fastdiam::decode<TestRegistry>(wire);
    if (not routed.hasValue() or routed.value()->as<TestMessage>() == nullptr or
        routed.value()->as<OtherMessage>() != nullptr)
    {
        return 9;
    }

    yautils::allocators::BlockAllocator<4096, 4096, 1024> blockPool;
    auto                                                  blockRouted = fastdiam::decode<TestRegistry>(wire, blockPool);
    if (not blockRouted.hasValue() or blockRouted.value()->as<TestMessage>() == nullptr)
    {
        return 23;
    }

    auto unknownWire = wire;
    store24(std::span(unknownWire).subspan(5, 3), 317U);
    auto unknown = fastdiam::decode<TestRegistry>(unknownWire);
    if (unknown.hasValue() or unknown.error()->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        return 10;
    }

    auto flagged = fastdiam::makeMessage<FlaggedMessage>(1U, 2U);
    if (not flagged)
    {
        return 11;
    }
    flagged->value.set(5U);
    std::vector<std::byte> flaggedWire(fastdiam::encodedSize(*flagged));
    const auto             flaggedWritten = fastdiam::encode(*flagged, flaggedWire);
    if (flaggedWritten != flaggedWire.size())
    {
        return 13;
    }
    if (std::to_integer<std::uint8_t>(flaggedWire[24]) != 0x60U)
    {
        return 12;
    }

    auto mustNot = fastdiam::makeMessage<MustNotMessage>(3U, 4U);
    if (not mustNot)
    {
        return 18;
    }
    mustNot->value.set(5U);
    std::vector<std::byte> mustNotWire(fastdiam::encodedSize(*mustNot));
    if (fastdiam::encode(*mustNot, mustNotWire) != mustNotWire.size() or
        std::to_integer<std::uint8_t>(mustNotWire[24]) != 0U)
    {
        return 19;
    }
    if (not fastdiam::decode<TestRegistry>(mustNotWire).hasValue())
    {
        return 20;
    }
    mustNotWire[24]    = std::byte {0x40};
    auto mustNotResult = fastdiam::decode<TestRegistry>(mustNotWire);
    if (mustNotResult.hasValue() or mustNotResult.error()->as<fastdiam::InvalidAvpFlagsError>() == nullptr)
    {
        return 21;
    }

    // A leaf larger than the old 4096-byte arena block must be served by the arena fallback.
    auto largeStringMessage = fastdiam::makeMessage<TestMessage>(0x13572468U, 0x24681357U);
    if (not largeStringMessage)
    {
        return 22;
    }
    const std::string largeText(5000U, 'x');
    largeStringMessage->id.set(9U);
    largeStringMessage->label.set(fastdiam::UTF8String {largeText});
    largeStringMessage->address.set(fastdiam::Address {fastdiam::AddressFamily::Ipv4, addressBytes});
    largeStringMessage->time.set(fastdiam::Time {7U});
    const auto             largeSize = fastdiam::encodedSize(*largeStringMessage);
    std::vector<std::byte> largeWire(largeSize);
    if (fastdiam::encode(*largeStringMessage, largeWire) != largeSize)
    {
        return 23;
    }
    auto largeDecoded = fastdiam::decodeTypedMessage<TestMessage>(largeWire);
    if (not largeDecoded.hasValue())
    {
        return 24;
    }
    if (largeDecoded.value()->label.get().view() != std::string_view(largeText))
    {
        return 25;
    }

    auto requiredGrouped = fastdiam::makeMessage<RequiredGroupedMessage>(0x11223344U, 0x55667788U);
    if (not requiredGrouped)
    {
        return 26;
    }
    const auto             requiredGroupedSize = fastdiam::encodedSize(*requiredGrouped);
    std::vector<std::byte> requiredGroupedWire(requiredGroupedSize);
    if (fastdiam::encode(*requiredGrouped, requiredGroupedWire) != requiredGroupedSize)
    {
        return 27;
    }
    auto requiredGroupedDecoded = fastdiam::decodeTypedMessage<RequiredGroupedMessage>(requiredGroupedWire);
    if (not requiredGroupedDecoded.hasValue())
    {
        return 28;
    }
    if (requiredGroupedDecoded.value()->group->leaf->value.get() != 0U)
    {
        return 29;
    }

    std::vector<std::byte> missingRequiredGroupWire(requiredGroupedWire.begin(), requiredGroupedWire.begin() + 20);
    store24(std::span(missingRequiredGroupWire).subspan(1, 3), 20U);
    auto missingRequiredGroup = fastdiam::decodeTypedMessage<RequiredGroupedMessage>(missingRequiredGroupWire);
    if (missingRequiredGroup.hasValue())
    {
        return 35;
    }
    auto* missingRequiredGroupError = missingRequiredGroup.error()->as<fastdiam::MissingRequiredAvpError>();
    if (missingRequiredGroupError == nullptr or missingRequiredGroupError->missing().code() != 59U)
    {
        return 36;
    }

    auto optionalGrouped = fastdiam::makeMessage<OptionalGroupedMessage>(0x31415926U, 0x27182818U);
    if (not optionalGrouped or optionalGrouped->group.exists())
    {
        return 30;
    }
    auto* optionalGroupData = optionalGrouped->group.operator->();
    if (optionalGroupData == nullptr)
    {
        return 31;
    }
    const auto& constOptionalGroup = optionalGrouped->group;
    if (constOptionalGroup.operator->() == nullptr or constOptionalGroup->leaf.operator->() == nullptr)
    {
        return 32;
    }
    const auto             optionalGroupedSize = fastdiam::encodedSize(*optionalGrouped);
    std::vector<std::byte> optionalGroupedWire(optionalGroupedSize);
    if (fastdiam::encode(*optionalGrouped, optionalGroupedWire) != optionalGroupedSize)
    {
        return 33;
    }
    if (not fastdiam::decodeTypedMessage<OptionalGroupedMessage>(optionalGroupedWire).hasValue())
    {
        return 34;
    }
    return 0;
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
