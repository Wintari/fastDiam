#include <fastdiam/core/decode.hpp>
#include <fastdiam/core/encode.hpp>
#include <fastdiam/core/message.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace fastdiam
{
using TestMessageValue =
    fastdiam::Avp<65000, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

struct TestMessageDataA
{
    fastdiam::Required<TestMessageValue> value;
};

struct TestMessageDataB
{
    fastdiam::Required<TestMessageValue> value;
};

struct TestMessageDataError
{
    fastdiam::Required<TestMessageValue> value;
};

struct AnyApplicationData
{
    fastdiam::Optional<fastdiam::Avp<123, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
                                                scalar;
    fastdiam::Repeated<fastdiam::RawAvp, 0, 10> extraAvps;
};
}  // namespace fastdiam

using TestMessageA     = fastdiam::Message<fastdiam::TestMessageDataA,
                                           fastdiam::ApplicationId<16777251U>,
                                           fastdiam::CommandCode<316U>,
                                           fastdiam::MessageType::Request,
                                           fastdiam::ProxiablePolicy::Allowed>;
using TestMessageB     = fastdiam::Message<fastdiam::TestMessageDataB,
                                           fastdiam::ApplicationId<16777251U>,
                                           fastdiam::CommandCode<316U>,
                                           fastdiam::MessageType::Answer>;
using TestMessageError = fastdiam::Message<fastdiam::TestMessageDataError,
                                           fastdiam::ApplicationId<16777251U>,
                                           fastdiam::CommandCode<316U>,
                                           fastdiam::MessageType::Error>;

using AnyApplicationMessage = fastdiam::Message<fastdiam::AnyApplicationData,
                                                fastdiam::AnyApplicationId,
                                                fastdiam::CommandCode<258U>,
                                                fastdiam::MessageType::Request>;
static_assert(not fastdiam::MessageInfo<AnyApplicationMessage>::hasFixedApplicationId);
static_assert(std::same_as<TestMessageA::DataType, fastdiam::TestMessageDataA>);
static_assert(std::same_as<fastdiam::MessageInfo<TestMessageA>::DataType, fastdiam::TestMessageDataA>);
static_assert(fastdiam::MessageInfo<TestMessageA>::applicationId == 16777251U);
static_assert(fastdiam::MessageInfo<TestMessageA>::commandCode == 316U);
static_assert(TestMessageA::applicationId == 16777251U);
static_assert(TestMessageA::commandCode == 316U);
static_assert(TestMessageA::kind == fastdiam::MessageType::Request);
static_assert(fastdiam::MessageInfo<TestMessageA>::kind == fastdiam::MessageType::Request);
static_assert(fastdiam::MessageInfo<TestMessageA>::isRequest);
static_assert(not fastdiam::MessageInfo<TestMessageA>::isError);
static_assert(fastdiam::MessageInfo<TestMessageError>::isError);
static_assert(fastdiam::MessageInfo<TestMessageA>::proxiableAllowed);
static_assert(std::has_virtual_destructor_v<fastdiam::BaseMessage>);
static_assert(std::derived_from<TestMessageA, fastdiam::BaseMessage>);
static_assert(std::derived_from<TestMessageA, fastdiam::TestMessageDataA>);
static_assert(not std::is_constructible_v<TestMessageA, const fastdiam::DiamHeader&, const fastdiam::ArenaPtr&>);

TEST(MessageTests, All)
{
    auto message = TestMessageA::create(0x11223344U, 0x55667788U, true, false);
    if (not message)
    {
        FAIL() << "legacy exit code " << 1;
    }
    if (message->getVersion() != 1U or message->getApplicationId() != 16777251U or message->getCommandCode() != 316U or
        message->getCommandFlags() != 0xC0U or message->getHopByHopId() != 0x11223344U or
        message->getEndToEndId() != 0x55667788U)
    {
        FAIL() << "legacy exit code " << 2;
    }

    auto* typed = message->as<TestMessageA>();
    if (typed == nullptr or typed != message.get() or message->as<TestMessageB>() != nullptr or
        message->as<TestMessageError>() != nullptr)
    {
        FAIL() << "legacy exit code " << 3;
    }

    if (not typed->value.set(42U) or message->value.get() != 42U)
    {
        FAIL() << "legacy exit code " << 4;
    }

    fastdiam::BaseMessage*       base      = message.get();
    const fastdiam::BaseMessage& constBase = *base;
    if (base->as<TestMessageA>() != typed or constBase.as<TestMessageA>() != typed)
    {
        FAIL() << "legacy exit code " << 5;
    }

    auto answer = TestMessageB::create(0U, 1U);
    if (not answer or answer->getCommandFlags() != 0U or answer->as<TestMessageB>() == nullptr or
        answer->as<TestMessageA>() != nullptr)
    {
        FAIL() << "legacy exit code " << 6;
    }

    auto errorAnswer = TestMessageError::create(0U, 1U);
    if (not errorAnswer or errorAnswer->getCommandFlags() != 0x20U or errorAnswer->as<TestMessageError>() == nullptr or
        errorAnswer->as<TestMessageB>() != nullptr)
    {
        FAIL() << "legacy exit code " << 7;
    }

    auto retransmitted = TestMessageA::create(0U, 1U, false, true);
    if (not retransmitted or retransmitted->getCommandFlags() != 0x90U)
    {
        FAIL() << "legacy exit code " << 8;
    }

    if (TestMessageB::create(0U, 1U, false, true))
    {
        FAIL() << "legacy exit code " << 9;
    }

    auto factoryArena = yautils::allocators::Arena::create();
    ASSERT_TRUE(factoryArena);
    const fastdiam::DiamHeader factoryHeader {fastdiam::diameterVersion,
                                              std::uint8_t {0x80U},
                                              316U,
                                              16777251U,
                                              0x11223344U,
                                              0x55667788U};
    auto                       created = TestMessageA::create(factoryHeader, factoryArena);
    ASSERT_TRUE(created);
    EXPECT_EQ(created->getCommandCode(), 316U);
    EXPECT_NE(created->as<TestMessageA>(), nullptr);

    const fastdiam::DiamHeader mismatchedHeader {fastdiam::diameterVersion,
                                                 std::uint8_t {0U},
                                                 316U,
                                                 16777251U,
                                                 0x11223344U,
                                                 0x55667788U};
    EXPECT_FALSE(TestMessageA::create(mismatchedHeader, factoryArena));
    EXPECT_TRUE(static_cast<bool>(TestMessageA::create(factoryHeader)));
    EXPECT_TRUE(static_cast<bool>(TestMessageA::create(factoryHeader, fastdiam::ArenaPtr {})));
    EXPECT_TRUE(static_cast<bool>(TestMessageA::create(0x1234U, 0x5678U, false, false, factoryArena)));
}

TEST(MessageTests, AnyApplicationId)
{
    auto message = AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->getApplicationId(), 0xCAFEBABEU);
    EXPECT_EQ(message->getCommandCode(), 258U);
    EXPECT_NE(message->as<AnyApplicationMessage>(), nullptr);
    EXPECT_FALSE(message->as<TestMessageA>() != nullptr);
    EXPECT_TRUE(fastdiam::MessageInfo<AnyApplicationMessage>::matches(*message));
}

TEST(MessageTests, PxyMetadataAndValidation)
{
    static_assert(not fastdiam::MessageInfo<AnyApplicationMessage>::proxiableAllowed);
    auto message = AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 1U, 2U);
    ASSERT_TRUE(message);
    std::vector<std::byte> wire(fastdiam::encodedSize(*message));
    ASSERT_EQ(fastdiam::encode(*message, wire), wire.size());
    wire[4]      = static_cast<std::byte>(wire[4] | std::byte {0x40});
    auto decoded = fastdiam::decodeMessage<AnyApplicationMessage>(wire);
    ASSERT_FALSE(not decoded.second);
    EXPECT_NE(decoded.second->as<fastdiam::InvalidHeaderFlagsError>(), nullptr);
    EXPECT_FALSE(AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 1U, 2U, true));
    EXPECT_TRUE(TestMessageA::create(1U, 2U, true));
}

TEST(MessageTests, AnyApplicationIdRegistry)
{
    using Registry = fastdiam::MessageRegistry<AnyApplicationMessage>;
    auto message   = AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    std::vector<std::byte> wire(fastdiam::encodedSize(*message));
    ASSERT_EQ(fastdiam::encode(*message, wire), wire.size());
    auto decoded = fastdiam::decode<Registry>(wire);
    ASSERT_TRUE(not decoded.second);
    EXPECT_EQ(decoded.first->getApplicationId(), 0xCAFEBABEU);
    EXPECT_NE(decoded.first->as<AnyApplicationMessage>(), nullptr);
}

TEST(MessageTests, RawAvpWildcard)
{
    using Registry = fastdiam::MessageRegistry<AnyApplicationMessage>;
    auto message   = AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    auto* raw = message->extraAvps.emplaceBack();
    ASSERT_NE(raw, nullptr);
    raw->avpCode  = 999U;
    raw->vendorId = 0U;
    raw->avpFlags = static_cast<std::uint8_t>(fastdiam::AvpFlag::None);
    const std::array<std::byte, 4> rawBytes {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    raw->value = rawBytes;
    std::vector<std::byte> wire(fastdiam::encodedSize(*message));
    ASSERT_EQ(fastdiam::encode(*message, wire), wire.size());
    auto decoded = fastdiam::decode<Registry>(wire);
    ASSERT_TRUE(not decoded.second);
    auto* decodedMessage = decoded.first->as<AnyApplicationMessage>();
    ASSERT_NE(decodedMessage, nullptr);
    ASSERT_EQ(decodedMessage->extraAvps.size(), 1U);
    const auto& decodedRaw = *decodedMessage->extraAvps.begin();
    EXPECT_EQ(decodedRaw.avpCode, 999U);
    EXPECT_EQ(decodedRaw.vendorId, 0U);
    EXPECT_EQ(decodedRaw.avpFlags, static_cast<std::uint8_t>(fastdiam::AvpFlag::None));
    ASSERT_EQ(decodedRaw.value.size(), rawBytes.size());
    EXPECT_TRUE(std::equal(decodedRaw.value.begin(), decodedRaw.value.end(), rawBytes.begin()));
}

TEST(MessageTests, RawAvpWildcardRejectsMandatory)
{
    using Registry = fastdiam::MessageRegistry<AnyApplicationMessage>;
    auto message   = AnyApplicationMessage::createWithApplicationId(0xCAFEBABEU, 0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    auto* raw = message->extraAvps.emplaceBack();
    ASSERT_NE(raw, nullptr);
    raw->avpCode  = 999U;
    raw->vendorId = 0U;
    raw->avpFlags = static_cast<std::uint8_t>(fastdiam::AvpFlag::Mandatory);
    const std::array<std::byte, 4> rawBytes {std::byte {1}, std::byte {2}, std::byte {3}, std::byte {4}};
    raw->value = rawBytes;
    std::vector<std::byte> wire(fastdiam::encodedSize(*message));
    ASSERT_EQ(fastdiam::encode(*message, wire), wire.size());
    auto decoded = fastdiam::decode<Registry>(wire);
    ASSERT_FALSE(not decoded.second);
    auto* error = decoded.second->as<fastdiam::UnknownMandatoryAvpError>();
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->getAvp().getKey().getCode(), 999U);
}
