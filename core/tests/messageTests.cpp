#include <fastdiam/core/message.hpp>
#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>

namespace fastdiam
{
struct TestMessageDataA
{
    std::uint32_t value = 0;
};

struct TestMessageDataB
{
    std::uint32_t value = 0;
};

struct TestMessageDataError
{
    std::uint32_t value = 0;
};
}  // namespace fastdiam

using TestMessageA = fastdiam::Message<fastdiam::TestMessageDataA, 16777251U, 316U, fastdiam::MessageType::Request>;
using TestMessageB = fastdiam::Message<fastdiam::TestMessageDataB, 16777251U, 316U, fastdiam::MessageType::Answer>;
using TestMessageError =
    fastdiam::Message<fastdiam::TestMessageDataError, 16777251U, 316U, fastdiam::MessageType::Error>;

static_assert(std::same_as<TestMessageA::DataType, fastdiam::TestMessageDataA>);
static_assert(std::same_as<fastdiam::MessageInfo<TestMessageA>::DataType, fastdiam::TestMessageDataA>);
static_assert(fastdiam::MessageInfo<TestMessageA>::applicationId == 16777251U);
static_assert(fastdiam::MessageInfo<TestMessageA>::commandCode == 316U);
static_assert(fastdiam::MessageInfo<TestMessageA>::kind == fastdiam::MessageType::Request);
static_assert(fastdiam::MessageInfo<TestMessageA>::isRequest);
static_assert(not fastdiam::MessageInfo<TestMessageA>::isError);
static_assert(fastdiam::MessageInfo<TestMessageError>::isError);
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
    if (message->version() != 1U or message->applicationId() != 16777251U or message->commandCode() != 316U or
        message->commandFlags() != 0xC0U or message->hopByHopId() != 0x11223344U or
        message->endToEndId() != 0x55667788U)
    {
        FAIL() << "legacy exit code " << 2;
    }

    auto* typed = message->as<TestMessageA>();
    if (typed == nullptr or typed != message.get() or message->as<TestMessageB>() != nullptr or
        message->as<TestMessageError>() != nullptr)
    {
        FAIL() << "legacy exit code " << 3;
    }

    typed->value = 42;
    if (message->value != 42)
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
    if (not answer or answer->commandFlags() != 0U or answer->as<TestMessageB>() == nullptr or
        answer->as<TestMessageA>() != nullptr)
    {
        FAIL() << "legacy exit code " << 6;
    }

    auto errorAnswer = TestMessageError::create(0U, 1U);
    if (not errorAnswer or errorAnswer->commandFlags() != 0x20U or errorAnswer->as<TestMessageError>() == nullptr or
        errorAnswer->as<TestMessageB>() != nullptr)
    {
        FAIL() << "legacy exit code " << 7;
    }

    auto retransmitted = TestMessageA::create(0U, 1U, false, true);
    if (not retransmitted or retransmitted->commandFlags() != 0x90U)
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
    EXPECT_EQ(created->commandCode(), 316U);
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
