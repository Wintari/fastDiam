#include <fastdiam/codec/bitMask.hpp>
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/codec/encode.hpp>
#include <fastdiam/codec/message.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace
{
enum class TestFlags : std::uint32_t
{
    Bit0 = 1U << 0U,
    Bit3 = 1U << 3U,
};

enum class WideFlags : std::uint64_t
{
    Top = 1ULL << 63U,
};

struct FlagsData
{
    fastdiam::Required<
        fastdiam::Avp<4000, 10415, fastdiam::BitMask<TestFlags>, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        flags;
    fastdiam::Optional<
        fastdiam::Avp<4001, 10415, fastdiam::BitMask<WideFlags>, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        wide;
};

using FlagsMessage = fastdiam::
    Message<FlagsData, fastdiam::ApplicationId<1U>, fastdiam::CommandCode<999U>, fastdiam::MessageType::Request>;
}  // namespace

static_assert(std::is_trivially_copyable_v<fastdiam::BitMask<TestFlags>>);
static_assert(std::is_standard_layout_v<fastdiam::BitMask<TestFlags>>);
static_assert(sizeof(fastdiam::BitMask<TestFlags>) == sizeof(std::uint32_t));
static_assert(sizeof(fastdiam::BitMask<WideFlags>) == sizeof(std::uint64_t));
static_assert(std::is_same_v<fastdiam::BitMask<TestFlags>::Underlying, std::uint32_t>);

TEST(FlagsTests, GetSetAndRawValue)
{
    fastdiam::BitMask<TestFlags> flags {};
    EXPECT_EQ(flags.value(), 0U);
    EXPECT_FALSE(flags.get(TestFlags::Bit0));

    flags.set(TestFlags::Bit0, true);
    flags.set(TestFlags::Bit3);
    EXPECT_TRUE(flags.get(TestFlags::Bit0));
    EXPECT_TRUE(flags.get(TestFlags::Bit3));
    EXPECT_EQ(flags.value(), 0x9U);

    flags.set(TestFlags::Bit0, false);
    EXPECT_FALSE(flags.get(TestFlags::Bit0));
    EXPECT_EQ(flags.value(), 0x8U);

    flags.set(0xA5000000U);
    EXPECT_EQ(flags.value(), 0xA5000000U);
    flags.set(TestFlags::Bit0, true);
    EXPECT_EQ(flags.value(), 0xA5000001U);
    EXPECT_FALSE(flags.get(TestFlags::Bit3));

    const fastdiam::BitMask<WideFlags> wide {static_cast<std::uint64_t>(WideFlags::Top)};
    EXPECT_TRUE(wide.get(WideFlags::Top));
    EXPECT_EQ(wide.value(), 0x8000000000000000ULL);
}

TEST(FlagsTests, MessageCodecAndArrowAccess)
{
    auto message = FlagsMessage::create(0x11223344U, 0x55667788U);
    ASSERT_TRUE(message);
    message->flags->set(TestFlags::Bit0, true);
    message->flags->set(TestFlags::Bit3, true);
    message->wide->set(WideFlags::Top, true);
    ASSERT_TRUE(message->wide.exists());

    EXPECT_TRUE(message->flags->get(TestFlags::Bit0));
    EXPECT_TRUE(message->flags->get(TestFlags::Bit3));
    EXPECT_EQ(message->flags->value(), 0x9U);
    EXPECT_TRUE(message->wide->get(WideFlags::Top));

    std::vector<std::byte> wire(fastdiam::encodedSize(*message));
    ASSERT_EQ(fastdiam::encode(*message, wire), wire.size());
    auto decoded = fastdiam::decodeMessage<FlagsMessage>(wire);
    ASSERT_TRUE(not decoded.second);
    const auto& result = decoded.first;
    ASSERT_TRUE(result->flags->get(TestFlags::Bit0));
    ASSERT_TRUE(result->flags->get(TestFlags::Bit3));
    EXPECT_EQ(result->flags->value(), 0x9U);
    ASSERT_TRUE(result->wide.exists());
    EXPECT_TRUE(result->wide->get(WideFlags::Top));
}
