// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test checks raw wire offsets after its own size assertions.
#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/encode.hpp>
#include <gtest/gtest.h>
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

struct OptionalScalarData
{
    fastdiam::Optional<fastdiam::Avp<70, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        number;
};
}  // namespace

using TestMessage            = fastdiam::Message<TestData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<commandCodeValue>,
                                                 fastdiam::MessageType::Request>;
using OtherMessage           = fastdiam::Message<OtherData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<317U>,
                                                 fastdiam::MessageType::Answer>;
using FlaggedMessage         = fastdiam::Message<FlaggedData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<318U>,
                                                 fastdiam::MessageType::Request>;
using MustNotMessage         = fastdiam::Message<MustNotData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<319U>,
                                                 fastdiam::MessageType::Request>;
using TestRegistry           = fastdiam::MessageRegistry<TestMessage, OtherMessage, MustNotMessage>;
using RequiredGroupedMessage = fastdiam::Message<RequiredGroupedMessageData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<320U>,
                                                 fastdiam::MessageType::Request>;
using OptionalGroupedMessage = fastdiam::Message<OptionalGroupedMessageData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<321U>,
                                                 fastdiam::MessageType::Request>;
using OptionalScalarMessage  = fastdiam::Message<OptionalScalarData,
                                                 fastdiam::ApplicationId<applicationIdValue>,
                                                 fastdiam::CommandCode<322U>,
                                                 fastdiam::MessageType::Request>;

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

TEST(EncodeTests, All)
{
    auto message = TestMessage::create(0x11223344U, 0x55667788U);
    if (not message)
    {
        FAIL() << "legacy exit code " << 1;
    }
    ASSERT_TRUE(message->id.set(7U));
    ASSERT_TRUE(message->label.set(fastdiam::UTF8String {"hello"}));
    auto* first  = message->numbers.emplaceBack();
    auto* second = message->numbers.emplaceBack();
    if (first == nullptr or second == nullptr)
    {
        FAIL() << "legacy exit code " << 2;
    }
    ASSERT_TRUE(first->set(1U));
    ASSERT_TRUE(second->set(2U));
    auto* nested = message->nested.operator->();
    if (nested == nullptr)
    {
        FAIL() << "legacy exit code " << 3;
    }
    ASSERT_TRUE(nested->value.set(42U));
    ASSERT_TRUE(message->address.set(fastdiam::Address {fastdiam::AddressFamily::Ipv4, addressBytes}));
    ASSERT_TRUE(message->time.set(fastdiam::Time {1234U}));

    const auto             total = fastdiam::encodedSize(*message);
    std::vector<std::byte> wire(total, std::byte {});
    if (fastdiam::encode(*message, wire) != total)
    {
        FAIL() << "legacy exit code " << 4;
    }
    if (std::to_integer<std::uint8_t>(wire[0]) != 1U or load24(std::span(wire).subspan(1, 3)) != total or
        load24(std::span(wire).subspan(5, 3)) != commandCodeValue)
    {
        FAIL() << "legacy exit code " << 5;
    }

    auto decoded = fastdiam::decodeMessage<TestMessage>(wire);
    if (decoded.second)
    {
        FAIL() << "legacy exit code " << 6;
    }
    const auto& result = decoded.first;
    if (result->id.get() != 7U or result->label.get().view() != "hello" or result->name.exists() or
        result->numbers.size() != 2U or result->numbers.front()->get() != 1U or not result->nested.exists() or
        result->nested->value.get() != 42U or result->address.get().getFamily() != fastdiam::AddressFamily::Ipv4 or
        result->address.get().getBytes().size() != 4U or result->time.get().getSecondsSince1900() != 1234U)
    {
        FAIL() << "legacy exit code " << 7;
    }
    if (fastdiam::encodedSize(*result) != total)
    {
        FAIL() << "legacy exit code " << 8;
    }

    auto routed = fastdiam::decode<TestRegistry>(wire);
    if (routed.second or routed.first->as<TestMessage>() == nullptr or routed.first->as<OtherMessage>() != nullptr)
    {
        FAIL() << "legacy exit code " << 9;
    }

    yautils::allocators::BlockAllocator<4096, 4096, 1024> blockPool;
    auto                                                  blockRouted = fastdiam::decode<TestRegistry>(wire, blockPool);
    if (blockRouted.second or blockRouted.first->as<TestMessage>() == nullptr)
    {
        FAIL() << "legacy exit code " << 23;
    }

    auto unknownWire = wire;
    store24(std::span(unknownWire).subspan(5, 3), 317U);
    auto unknown = fastdiam::decode<TestRegistry>(unknownWire);
    if (not unknown.second or unknown.second->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 10;
    }

    auto flagged = FlaggedMessage::create(1U, 2U);
    if (not flagged)
    {
        FAIL() << "legacy exit code " << 11;
    }
    ASSERT_TRUE(flagged->value.set(5U));
    std::vector<std::byte> flaggedWire(fastdiam::encodedSize(*flagged));
    const auto             flaggedWritten = fastdiam::encode(*flagged, flaggedWire);
    if (flaggedWritten != flaggedWire.size())
    {
        FAIL() << "legacy exit code " << 13;
    }
    if (std::to_integer<std::uint8_t>(flaggedWire[24]) != 0x60U)
    {
        FAIL() << "legacy exit code " << 12;
    }

    auto mustNot = MustNotMessage::create(3U, 4U);
    if (not mustNot)
    {
        FAIL() << "legacy exit code " << 18;
    }
    ASSERT_TRUE(mustNot->value.set(5U));
    std::vector<std::byte> mustNotWire(fastdiam::encodedSize(*mustNot));
    if (fastdiam::encode(*mustNot, mustNotWire) != mustNotWire.size() or
        std::to_integer<std::uint8_t>(mustNotWire[24]) != 0U)
    {
        FAIL() << "legacy exit code " << 19;
    }
    if (fastdiam::decode<TestRegistry>(mustNotWire).second)
    {
        FAIL() << "legacy exit code " << 20;
    }
    mustNotWire[24]    = std::byte {0x40};
    auto mustNotResult = fastdiam::decode<TestRegistry>(mustNotWire);
    if (not mustNotResult.second or mustNotResult.second->as<fastdiam::InvalidAvpFlagsError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 21;
    }

    // A leaf larger than the old 4096-byte arena block must be served by the arena fallback.
    auto largeStringMessage = TestMessage::create(0x13572468U, 0x24681357U);
    if (not largeStringMessage)
    {
        FAIL() << "legacy exit code " << 22;
    }
    const std::string largeText(5000U, 'x');
    ASSERT_TRUE(largeStringMessage->id.set(9U));
    ASSERT_TRUE(largeStringMessage->label.set(fastdiam::UTF8String {largeText}));
    ASSERT_TRUE(largeStringMessage->address.set(fastdiam::Address {fastdiam::AddressFamily::Ipv4, addressBytes}));
    ASSERT_TRUE(largeStringMessage->time.set(fastdiam::Time {7U}));
    const auto             largeSize = fastdiam::encodedSize(*largeStringMessage);
    std::vector<std::byte> largeWire(largeSize);
    if (fastdiam::encode(*largeStringMessage, largeWire) != largeSize)
    {
        FAIL() << "legacy exit code " << 23;
    }
    auto largeDecoded = fastdiam::decodeMessage<TestMessage>(largeWire);
    if (largeDecoded.second)
    {
        FAIL() << "legacy exit code " << 24;
    }
    if (largeDecoded.first->label.get().view() != std::string_view(largeText))
    {
        FAIL() << "legacy exit code " << 25;
    }

    auto requiredGrouped = RequiredGroupedMessage::create(0x11223344U, 0x55667788U);
    if (not requiredGrouped)
    {
        FAIL() << "legacy exit code " << 26;
    }
    const auto             requiredGroupedSize = fastdiam::encodedSize(*requiredGrouped);
    std::vector<std::byte> requiredGroupedWire(requiredGroupedSize);
    if (fastdiam::encode(*requiredGrouped, requiredGroupedWire) != requiredGroupedSize)
    {
        FAIL() << "legacy exit code " << 27;
    }
    auto requiredGroupedDecoded = fastdiam::decodeMessage<RequiredGroupedMessage>(requiredGroupedWire);
    if (requiredGroupedDecoded.second)
    {
        FAIL() << "legacy exit code " << 28;
    }
    if (requiredGroupedDecoded.first->group->leaf->value.get() != 0U)
    {
        FAIL() << "legacy exit code " << 29;
    }

    std::vector<std::byte> missingRequiredGroupWire(requiredGroupedWire.begin(), requiredGroupedWire.begin() + 20);
    store24(std::span(missingRequiredGroupWire).subspan(1, 3), 20U);
    auto missingRequiredGroup = fastdiam::decodeMessage<RequiredGroupedMessage>(missingRequiredGroupWire);
    if (not missingRequiredGroup.second)
    {
        FAIL() << "legacy exit code " << 35;
    }
    auto* missingRequiredGroupError = missingRequiredGroup.second->as<fastdiam::MissingRequiredAvpError>();
    if (missingRequiredGroupError == nullptr or missingRequiredGroupError->getMissing().getCode() != 59U)
    {
        FAIL() << "legacy exit code " << 36;
    }

    auto optionalGrouped = OptionalGroupedMessage::create(0x31415926U, 0x27182818U);
    if (not optionalGrouped or optionalGrouped->group.exists())
    {
        FAIL() << "legacy exit code " << 30;
    }
    auto* optionalGroupData = optionalGrouped->group.operator->();
    if (optionalGroupData == nullptr)
    {
        FAIL() << "legacy exit code " << 31;
    }
    const auto& constOptionalGroup = optionalGrouped->group;
    if (constOptionalGroup.operator->() == nullptr or constOptionalGroup->leaf.operator->() == nullptr)
    {
        FAIL() << "legacy exit code " << 32;
    }
    const auto             optionalGroupedSize = fastdiam::encodedSize(*optionalGrouped);
    std::vector<std::byte> optionalGroupedWire(optionalGroupedSize);
    if (fastdiam::encode(*optionalGrouped, optionalGroupedWire) != optionalGroupedSize)
    {
        FAIL() << "legacy exit code " << 33;
    }
    if (fastdiam::decodeMessage<OptionalGroupedMessage>(optionalGroupedWire).second)
    {
        FAIL() << "legacy exit code " << 34;
    }

    RequiredGroupedMessageData partiallyMaterialized {};
    if (fastdiam::details::bindArenaToData(partiallyMaterialized, nullptr) or
        partiallyMaterialized.group.operator->() != nullptr or
        fastdiam::details::requiredGroupedFieldsMaterialized(partiallyMaterialized))
    {
        FAIL() << "legacy exit code " << 37;
    }
    const auto materializationArena = yautils::allocators::Arena::create();
    if (not materializationArena or
        not fastdiam::details::bindArenaToData(partiallyMaterialized, materializationArena.get()) or
        not fastdiam::details::requiredGroupedFieldsMaterialized(partiallyMaterialized) or
        partiallyMaterialized.group.operator->() == nullptr or
        partiallyMaterialized.group->leaf.operator->() == nullptr)
    {
        FAIL() << "legacy exit code " << 38;
    }

    auto optionalScalar = OptionalScalarMessage::create(11U, 12U);
    if (not optionalScalar or optionalScalar->number.exists())
    {
        FAIL() << "legacy exit code " << 39;
    }
    auto* scalarValue = optionalScalar->number.value();
    if (scalarValue == nullptr or optionalScalar->number.exists())
    {
        FAIL() << "legacy exit code " << 40;
    }
    const auto& constScalar = optionalScalar->number;
    if (constScalar.value() != scalarValue or constScalar.operator->() != scalarValue or constScalar.exists())
    {
        FAIL() << "legacy exit code " << 41;
    }
    auto* scalarNew = optionalScalar->number.valueOrNew();
    if (scalarNew != scalarValue or not optionalScalar->number.exists())
    {
        FAIL() << "legacy exit code " << 42;
    }

    auto scalarSet = OptionalScalarMessage::create(13U, 14U);
    if (not scalarSet or scalarSet->number.exists())
    {
        FAIL() << "legacy exit code " << 43;
    }
    ASSERT_TRUE(scalarSet->number.set(7U));
    if (not scalarSet->number.exists() or *scalarSet->number.value() != 7U)
    {
        FAIL() << "legacy exit code " << 44;
    }

    auto scalarValueWrite = OptionalScalarMessage::create(15U, 16U);
    if (not scalarValueWrite or scalarValueWrite->number.exists())
    {
        FAIL() << "legacy exit code " << 45;
    }
    *scalarValueWrite->number.value() = 8U;
    if (scalarValueWrite->number.exists() or *scalarValueWrite->number.value() != 8U)
    {
        FAIL() << "legacy exit code " << 46;
    }

    auto groupedRead = OptionalGroupedMessage::create(17U, 18U);
    if (not groupedRead or groupedRead->group.exists() or groupedRead->group.value() != nullptr)
    {
        FAIL() << "legacy exit code " << 47;
    }
    const auto& groupedConst = groupedRead->group;
    if (groupedConst.operator->() != nullptr or groupedConst.exists())
    {
        FAIL() << "legacy exit code " << 48;
    }
    auto* groupedValue = groupedRead->group.valueOrNew();
    if (groupedValue == nullptr or not groupedRead->group.exists() or groupedRead->group.value() != groupedValue)
    {
        FAIL() << "legacy exit code " << 49;
    }

    auto groupedOperator = OptionalGroupedMessage::create(19U, 20U);
    if (not groupedOperator or groupedOperator->group.exists())
    {
        FAIL() << "legacy exit code " << 50;
    }
    if (groupedOperator->group.operator->() == nullptr or not groupedOperator->group.exists())
    {
        FAIL() << "legacy exit code " << 51;
    }
    auto scalarOperator = OptionalScalarMessage::create(21U, 22U);
    if (not scalarOperator or scalarOperator->number.exists())
    {
        FAIL() << "legacy exit code " << 53;
    }
    if (scalarOperator->number.operator->() == nullptr or not scalarOperator->number.exists())
    {
        FAIL() << "legacy exit code " << 54;
    }
    auto scalarDeref = OptionalScalarMessage::create(23U, 24U);
    if (not scalarDeref or scalarDeref->number.exists())
    {
        FAIL() << "legacy exit code " << 55;
    }
    *scalarDeref->number = 13U;
    if (not scalarDeref->number.exists() or scalarDeref->number.value() == nullptr or
        *scalarDeref->number.value() != 13U)
    {
        FAIL() << "legacy exit code " << 56;
    }
    if (requiredGrouped->group.value() == nullptr or
        requiredGrouped->group.value() != requiredGrouped->group.operator->())
    {
        FAIL() << "legacy exit code " << 52;
    }
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
