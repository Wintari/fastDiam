// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helpers build wire bytes.
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/dictionary/avps/common.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <yautils/allocators/blockAllocator.hpp>

namespace
{
constexpr std::uint32_t applicationId = 16777251U;
constexpr std::uint32_t commandCode   = 316U;
constexpr std::uint32_t hopByHop      = 0x11223344U;
constexpr std::uint32_t endToEnd      = 0x55667788U;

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
    fastdiam::
        Repeated<fastdiam::Avp<13, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>, 1, 3>
                                                                                                           numbers;
    fastdiam::Optional<fastdiam::Avp<14, 0, NestedData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>> nested;
    fastdiam::Repeated<fastdiam::Avp<15, 0, NestedData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>, 0, 2>
        nestedList;
};

using TestMessage   = fastdiam::Message<TestData,
                                        fastdiam::ApplicationId<applicationId>,
                                        fastdiam::CommandCode<commandCode>,
                                        fastdiam::MessageType::Request>;
using WidePsMessage = fastdiam::Message<fastdiam::PsInformation,
                                        fastdiam::ApplicationId<applicationId>,
                                        fastdiam::CommandCode<commandCode>,
                                        fastdiam::MessageType::Request>;
using WrongMessage  = fastdiam::Message<TestData,
                                        fastdiam::ApplicationId<applicationId>,
                                        fastdiam::CommandCode<commandCode>,
                                        fastdiam::MessageType::Answer>;

static_assert(fastdiam::GroupedValue<NestedData>);
static_assert(fastdiam::GroupedValue<TestData>);
static_assert(fastdiam::AvpSchema<NestedData>::fieldCount == 2);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(21U, 0U)) != nullptr);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(21U, 0U))->index == 0);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(22U, 0U))->index == 1);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(23U, 0U)) == nullptr);
static_assert(fastdiam::AvpSchema<NestedData>::requiredMask.test(0));
static_assert(not fastdiam::AvpSchema<NestedData>::requiredMask.test(1));
static_assert(fastdiam::AvpSchema<fastdiam::PsInformation>::fieldCount == 74);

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

std::vector<std::byte> u32(std::uint32_t value)
{
    std::vector<std::byte> result(4, std::byte {});
    store32(result, value);
    return result;
}

std::vector<std::byte> text(std::string_view value)
{
    std::vector<std::byte> result(value.size(), std::byte {});
    std::ranges::transform(value, result.begin(), [](char item) { return static_cast<std::byte>(item); });
    return result;
}

void appendAvp(std::vector<std::byte>& out, std::uint32_t code, std::uint8_t flags, const std::vector<std::byte>& value)
{
    const auto length  = static_cast<std::uint32_t>(8U + value.size());
    const auto padded  = static_cast<std::size_t>((length + 3U) & ~std::uint32_t {3U});
    const auto oldSize = out.size();
    out.resize(oldSize + padded, std::byte {});
    store32(std::span(out).subspan(oldSize, 4), code);
    out[oldSize + 4] = static_cast<std::byte>(flags);
    store24(std::span(out).subspan(oldSize + 5, 3), length);
    std::ranges::copy(value, out.begin() + static_cast<std::ptrdiff_t>(oldSize + 8));
}

void appendVendorAvp(std::vector<std::byte>&       out,
                     std::uint32_t                 code,
                     std::uint8_t                  flags,
                     std::uint32_t                 vendor,
                     const std::vector<std::byte>& value)
{
    const auto length  = static_cast<std::uint32_t>(12U + value.size());
    const auto padded  = static_cast<std::size_t>((length + 3U) & ~std::uint32_t {3U});
    const auto oldSize = out.size();
    out.resize(oldSize + padded, std::byte {});
    store32(std::span(out).subspan(oldSize, 4), code);
    out[oldSize + 4] = static_cast<std::byte>(flags);
    store24(std::span(out).subspan(oldSize + 5, 3), length);
    store32(std::span(out).subspan(oldSize + 8, 4), vendor);
    std::ranges::copy(value, out.begin() + static_cast<std::ptrdiff_t>(oldSize + 12));
}

std::vector<std::byte> makeNested(std::uint32_t value, std::string_view textData, bool withText)
{
    std::vector<std::byte> result;
    appendAvp(result, 21U, 0U, u32(value));
    if (withText)
    {
        appendAvp(result, 22U, 0U, text(textData));
    }
    return result;
}

std::vector<std::byte> makeData(std::uint32_t id = 7U, std::size_t numberCount = 2U, bool withNested = true)
{
    std::vector<std::byte> result;
    appendAvp(result, 11U, 0U, u32(id));
    appendAvp(result, 12U, 0U, text("alice"));
    for (std::uint32_t index = 0; index < numberCount; ++index)
    {
        appendAvp(result, 13U, 0U, u32(5U + index));
    }
    if (withNested)
    {
        appendAvp(result, 14U, 0U, makeNested(42U, "inner", true));
        appendAvp(result, 15U, 0U, makeNested(43U, "", false));
        appendAvp(result, 15U, 0U, makeNested(44U, "two", true));
    }
    return result;
}

std::vector<std::byte> makeWire(const std::vector<std::byte>& data, std::uint8_t flags = 0x80U)
{
    const auto             total = static_cast<std::uint32_t>(20U + data.size());
    std::vector<std::byte> result(total, std::byte {});
    result[0] = std::byte {1};
    store24(std::span(result).subspan(1, 3), total);
    result[4] = static_cast<std::byte>(flags);
    store24(std::span(result).subspan(5, 3), commandCode);
    store32(std::span(result).subspan(8, 4), applicationId);
    store32(std::span(result).subspan(12, 4), hopByHop);
    store32(std::span(result).subspan(16, 4), endToEnd);
    std::ranges::copy(data, result.begin() + 20);
    return result;
}
class CountingBlockSource
{
public:
    [[nodiscard]] std::size_t blockSize() const noexcept { return decltype(pool)::blockSize(); }
    [[nodiscard]] std::size_t blockAlignment() const noexcept { return decltype(pool)::blockAlignment(); }
    [[nodiscard]] std::size_t getActiveBlocks() const noexcept { return activeBlocks; }

    [[nodiscard]] void* allocateBlock() noexcept
    {
        auto* block = pool.allocateBlock();
        if (block != nullptr)
        {
            ++activeBlocks;
        }
        return block;
    }

    void releaseBlock(void* block) noexcept
    {
        if (block != nullptr)
        {
            --activeBlocks;
            pool.releaseBlock(block);
        }
    }

private:
    yautils::allocators::BlockAllocator<4096, 4096, 64> pool;
    std::size_t                                         activeBlocks = 0;
};

}  // namespace

TEST(AvpDecoderTests, All)
{
    auto wire   = makeWire(makeData());
    auto result = fastdiam::decodeMessage<TestMessage>(wire);
    if (result.second)
    {
        FAIL() << "legacy exit code " << 1;
    }
    const auto& message = result.first;
    if (message->id.get() != 7U or not message->name.exists() or message->name.value()->view() != "alice")
    {
        FAIL() << "legacy exit code " << 2;
    }
    if (message->numbers.size() != 2U)
    {
        FAIL() << "legacy exit code " << 3;
    }
    auto numberIt = message->numbers.begin();
    if (numberIt == message->numbers.end() or numberIt->get() != 5U)
    {
        FAIL() << "legacy exit code " << 3;
    }
    ++numberIt;
    if (numberIt == message->numbers.end() or numberIt->get() != 6U)
    {
        FAIL() << "legacy exit code " << 3;
    }
    ++numberIt;
    if (numberIt != message->numbers.end())
    {
        FAIL() << "legacy exit code " << 3;
    }
    if (not message->nested.exists() or message->nested->value.get() != 42U or
        message->nested->text.value()->view() != "inner")
    {
        FAIL() << "legacy exit code " << 4;
    }
    if (message->nestedList.size() != 2U)
    {
        FAIL() << "legacy exit code " << 5;
    }
    auto nestedIt = message->nestedList.begin();
    if (nestedIt == message->nestedList.end() or (*nestedIt)->value.get() != 43U or (*nestedIt)->text.exists())
    {
        FAIL() << "legacy exit code " << 5;
    }
    ++nestedIt;
    if (nestedIt == message->nestedList.end() or (*nestedIt)->text.value()->view() != "two")
    {
        FAIL() << "legacy exit code " << 5;
    }
    ++nestedIt;
    if (nestedIt != message->nestedList.end())
    {
        FAIL() << "legacy exit code " << 5;
    }
    const auto savedText = message->name.value()->view();
    wire.assign(wire.size(), std::byte {0xAA});
    if (savedText != "alice" or message->name.value()->view() != "alice")
    {
        FAIL() << "legacy exit code " << 7;
    }

    std::vector<std::byte> reorderedData;
    appendAvp(reorderedData, 13U, 0U, u32(5U));
    appendAvp(reorderedData, 11U, 0U, u32(7U));
    appendAvp(reorderedData, 12U, 0U, text("ordered"));
    auto reorderedResult = fastdiam::decodeMessage<TestMessage>(makeWire(reorderedData));
    if (reorderedResult.second or reorderedResult.first->id.get() != 7U or
        reorderedResult.first->name.value()->view() != "ordered" or reorderedResult.first->numbers.size() != 1U)
    {
        FAIL() << "legacy exit code " << 8;
    }

    auto wrongMessage = fastdiam::decodeMessage<WrongMessage>(makeWire(makeData()));
    if (not wrongMessage.second or wrongMessage.second->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 9;
    }

    auto missingData = makeData(7U, 2U, false);
    missingData.erase(missingData.begin(), missingData.begin() + 12);
    auto missingResult = fastdiam::decodeMessage<TestMessage>(makeWire(missingData));
    if (not missingResult.second)
    {
        FAIL() << "legacy exit code " << 10;
    }
    auto* missingError = missingResult.second->as<fastdiam::MissingRequiredAvpError>();
    if (missingError == nullptr or missingError->getMissing().getCode() != 11U or
        missingError->getMissing().getVendor() != 0U)
    {
        FAIL() << "legacy exit code " << 11;
    }

    auto duplicateData = makeData(7U, 2U, false);
    appendAvp(duplicateData, 12U, 0U, text("again"));
    auto duplicateResult = fastdiam::decodeMessage<TestMessage>(makeWire(duplicateData));
    if (not duplicateResult.second)
    {
        FAIL() << "legacy exit code " << 12;
    }
    auto* duplicateError = duplicateResult.second->as<fastdiam::AvpOccursTooManyTimesError>();
    if (duplicateError == nullptr or duplicateError->getMaximum() != 1U or
        duplicateError->getAvp().getKey().getCode() != 12U or duplicateError->getAvp().getAvailableBytes() != 13U)
    {
        FAIL() << "legacy exit code " << 13;
    }

    if (fastdiam::decodeMessage<TestMessage>(makeWire(makeData(7U, 3U, false))).second)
    {
        FAIL() << "legacy exit code " << 6;
    }

    auto tooManyResult = fastdiam::decodeMessage<TestMessage>(makeWire(makeData(7U, 4U, false)));
    if (not tooManyResult.second)
    {
        FAIL() << "legacy exit code " << 14;
    }
    auto* tooManyError = tooManyResult.second->as<fastdiam::AvpOccursTooManyTimesError>();
    if (tooManyError == nullptr or tooManyError->getMaximum() != 3U or tooManyError->getAvp().getKey().getCode() != 13U)
    {
        FAIL() << "legacy exit code " << 16;
    }

    auto tooFewResult = fastdiam::decodeMessage<TestMessage>(makeWire(makeData(7U, 0U, false)));
    if (not tooFewResult.second)
    {
        FAIL() << "legacy exit code " << 15;
    }
    auto* tooFewError = tooFewResult.second->as<fastdiam::AvpOccursTooFewTimesError>();
    if (tooFewError == nullptr or tooFewError->getMinimum() != 1U or tooFewError->getActual() != 0U or
        tooFewError->getKey().getCode() != 13U)
    {
        FAIL() << "legacy exit code " << 24;
    }

    auto unknownOptionalData = makeData(7U, 2U, false);
    appendAvp(unknownOptionalData, 200U, 0U, u32(1U));
    if (fastdiam::decodeMessage<TestMessage>(makeWire(unknownOptionalData)).second)
    {
        FAIL() << "legacy exit code " << 17;
    }

    auto unknownMandatoryData = makeData(7U, 2U, false);
    appendAvp(unknownMandatoryData, 200U, 0x40U, u32(1U));
    auto unknownResult = fastdiam::decodeMessage<TestMessage>(makeWire(unknownMandatoryData));
    if (not unknownResult.second)
    {
        FAIL() << "legacy exit code " << 18;
    }
    auto* unknownError = unknownResult.second->as<fastdiam::UnknownMandatoryAvpError>();
    if (unknownError == nullptr or unknownError->getAvp().getKey().getCode() != 200U)
    {
        FAIL() << "legacy exit code " << 19;
    }

    std::vector<std::byte> shortIdData;
    appendAvp(shortIdData, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    appendAvp(shortIdData, 12U, 0U, text("alice"));
    appendAvp(shortIdData, 13U, 0U, u32(5U));
    auto shortIdResult = fastdiam::decodeMessage<TestMessage>(makeWire(shortIdData));
    if (not shortIdResult.second or shortIdResult.second->as<fastdiam::InvalidAvpValueError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 20;
    }

    std::vector<std::byte> badNested;
    appendAvp(badNested, 22U, 0U, text("inner"));
    auto nestedData = makeData(7U, 1U, false);
    appendAvp(nestedData, 14U, 0U, badNested);
    auto nestedResult = fastdiam::decodeMessage<TestMessage>(makeWire(nestedData));
    if (not nestedResult.second)
    {
        FAIL() << "legacy exit code " << 21;
    }
    auto* nestedError = nestedResult.second->as<fastdiam::MissingRequiredAvpError>();
    if (nestedError == nullptr or nestedError->getMissing().getCode() != 21U)
    {
        FAIL() << "legacy exit code " << 22;
    }

    auto made = TestMessage::create(0x12345678U, 0x9ABCDEF0U);
    if (not made)
    {
        FAIL() << "legacy exit code " << 23;
    }
    if (made->nested.exists())
    {
        FAIL() << "legacy exit code " << 25;
    }
    auto* madeNested = made->nested.operator->();
    if (madeNested == nullptr or not made->nested.exists())
    {
        FAIL() << "legacy exit code " << 26;
    }
    ASSERT_TRUE(madeNested->value.set(42U));
    auto* extra = made->numbers.emplaceBack();
    if (extra == nullptr or made->numbers.size() != 1U)
    {
        FAIL() << "legacy exit code " << 27;
    }
    ASSERT_TRUE(extra->set(5U));
    auto* extraNested = made->nestedList.emplaceBack();
    if (extraNested == nullptr)
    {
        FAIL() << "legacy exit code " << 28;
    }
    auto* extraData = extraNested->operator->();
    if (extraData == nullptr)
    {
        FAIL() << "legacy exit code " << 29;
    }

    // 5.3: malformed AVP length is the first error; Expected holds only the ErrorPtr, never a partial DTO.
    auto badLengthData = makeData();
    store24(std::span(badLengthData).subspan(5, 3), 3U);
    auto badLengthResult = fastdiam::decodeMessage<TestMessage>(makeWire(badLengthData));
    if (not badLengthResult.second)
    {
        FAIL() << "legacy exit code " << 30;
    }
    auto* badLengthError = badLengthResult.second->as<fastdiam::InvalidAvpLengthError>();
    if (badLengthError == nullptr or badLengthError->getErrorCode() != fastdiam::ErrorCode::InvalidAvpLength)
    {
        FAIL() << "legacy exit code " << 31;
    }

    // 5.4: decoded fields own arena data and stay valid after the input vector is destroyed.
    {
        CountingBlockSource               source;
        fastdiam::MessagePtr<TestMessage> ownedMessage;
        {
            auto lifetimeWire   = makeWire(makeData());
            auto lifetimeResult = fastdiam::decodeMessage<TestMessage>(lifetimeWire, source);
            if (lifetimeResult.second)
            {
                FAIL() << "legacy exit code " << 32;
            }
            ownedMessage = std::move(lifetimeResult.first);
        }
        if (source.getActiveBlocks() == 0 or message->name.value()->view() != "alice" or
            message->nested->text.value()->view() != "inner" or message->nestedList.size() != 2U or
            message->numbers.size() != 2U)
        {
            FAIL() << "legacy exit code " << 33;
        }
        auto retained = ownedMessage;
        ownedMessage.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.getActiveBlocks() == 0 or retained->name.value()->view() != "alice")
        {
            FAIL() << "legacy exit code " << 34;
        }
        retained.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.getActiveBlocks() != 0)
        {
            FAIL() << "legacy exit code " << 35;
        }
    }

    // 5.4: an error keeps the arena alive after input is gone and the message candidate was dropped.
    {
        CountingBlockSource source;
        fastdiam::ErrorPtr  error;
        {
            auto shortIdWire = makeWire(shortIdData);
            auto errorResult = fastdiam::decodeMessage<TestMessage>(shortIdWire, source);
            if (not errorResult.second)
            {
                FAIL() << "legacy exit code " << 36;
            }
            error = std::move(errorResult.second);
        }
        auto* valueError = error->as<fastdiam::InvalidAvpValueError>();
        if (valueError == nullptr or valueError->getErrorCode() != fastdiam::ErrorCode::InvalidAvpValue or
            valueError->getVersion() != 1U or valueError->getAvp().getKey().getCode() != 11U or
            source.getActiveBlocks() == 0)
        {
            FAIL() << "legacy exit code " << 37;
        }
        auto retained = error;
        error.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.getActiveBlocks() == 0 or retained->as<fastdiam::InvalidAvpValueError>() == nullptr)
        {
            FAIL() << "legacy exit code " << 38;
        }
        retained.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.getActiveBlocks() != 0)
        {
            FAIL() << "legacy exit code " << 39;
        }
    }
}
TEST(AvpDecoderTests, FirstErrorOrderPreserved)
{
    // Duplicate check runs before the value of the duplicate AVP is decoded.
    auto duplicateBeforeInvalid = makeData(7U, 2U, false);
    appendAvp(duplicateBeforeInvalid, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    auto duplicateOrderResult = fastdiam::decodeMessage<TestMessage>(makeWire(duplicateBeforeInvalid));
    ASSERT_FALSE(not duplicateOrderResult.second);
    auto* duplicateOrderError = duplicateOrderResult.second->as<fastdiam::AvpOccursTooManyTimesError>();
    ASSERT_NE(duplicateOrderError, nullptr);
    EXPECT_EQ(duplicateOrderError->getAvp().getKey().getCode(), 11U);

    // An invalid value in the first required AVP wins over a duplicate later in the message.
    std::vector<std::byte> invalidBeforeDuplicate;
    appendAvp(invalidBeforeDuplicate, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    appendAvp(invalidBeforeDuplicate, 12U, 0U, text("alice"));
    appendAvp(invalidBeforeDuplicate, 12U, 0U, text("again"));
    appendAvp(invalidBeforeDuplicate, 13U, 0U, u32(5U));
    auto invalidOrderResult = fastdiam::decodeMessage<TestMessage>(makeWire(invalidBeforeDuplicate));
    ASSERT_FALSE(not invalidOrderResult.second);
    EXPECT_NE(invalidOrderResult.second->as<fastdiam::InvalidAvpValueError>(), nullptr);
    EXPECT_EQ(invalidOrderResult.second->as<fastdiam::InvalidAvpValueError>()->getAvp().getKey().getCode(), 11U);
}

struct UnboundedRepeatedData
{
    fastdiam::Required<fastdiam::Avp<31, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>> id;
    fastdiam::Repeated<fastdiam::Avp<32, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>,
                       0,
                       std::numeric_limits<std::size_t>::max()>
        values;
};

using UnboundedRepeatedMessage = fastdiam::Message<UnboundedRepeatedData,
                                                   fastdiam::ApplicationId<applicationId>,
                                                   fastdiam::CommandCode<commandCode>,
                                                   fastdiam::MessageType::Request>;

TEST(AvpDecoderTests, UnboundedRepeatedAcceptsMultiple)
{
    std::vector<std::byte> data;
    appendAvp(data, 31U, 0U, u32(7U));
    for (std::uint32_t value = 0; value < 6U; ++value)
    {
        appendAvp(data, 32U, 0U, u32(value));
    }
    auto result = fastdiam::decodeMessage<UnboundedRepeatedMessage>(makeWire(data));
    ASSERT_TRUE(not result.second);
    EXPECT_EQ(result.first->id.get(), 7U);
    EXPECT_EQ(result.first->values.size(), 6U);
}

TEST(AvpDecoderTests, VendorFlagRequiresVendorId)
{
    auto data = makeData();
    appendVendorAvp(data, 12U, static_cast<std::uint8_t>(fastdiam::AvpFlag::Vendor), 0U, text("bad"));
    auto result = fastdiam::decodeMessage<TestMessage>(makeWire(data));
    ASSERT_FALSE(not result.second);
    EXPECT_NE(result.second->as<fastdiam::InvalidAvpFlagsError>(), nullptr);
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

TEST(AvpDecoderTests, UnknownMandatoryReturnsPartialMessage)
{
    std::vector<std::byte> data;
    appendAvp(data, 11U, 0U, u32(7U));
    appendAvp(data, 200U, 0x40U, u32(9U));
    appendAvp(data, 12U, 0U, text("alice"));
    appendAvp(data, 13U, 0U, u32(5U));
    appendAvp(data, 13U, 0U, u32(6U));

    auto [message, error] = fastdiam::decodeMessage<TestMessage>(makeWire(data));
    ASSERT_TRUE(message);
    ASSERT_TRUE(error);
    auto* unknownError = error->as<fastdiam::UnknownMandatoryAvpError>();
    ASSERT_NE(unknownError, nullptr);
    EXPECT_EQ(unknownError->getAvp().getKey().getCode(), 200U);
    EXPECT_EQ(message->id.get(), 7U);
    ASSERT_TRUE(message->name.exists());
    EXPECT_EQ(message->name.value()->view(), "alice");
    EXPECT_EQ(message->numbers.size(), 2U);
}

TEST(AvpDecoderTests, FirstUnknownMandatoryErrorIsKept)
{
    std::vector<std::byte> data;
    appendAvp(data, 11U, 0U, u32(7U));
    appendAvp(data, 200U, 0x40U, u32(1U));
    appendAvp(data, 201U, 0x40U, u32(2U));
    appendAvp(data, 12U, 0U, text("alice"));
    appendAvp(data, 13U, 0U, u32(5U));
    appendAvp(data, 13U, 0U, u32(6U));

    auto [message, error] = fastdiam::decodeMessage<TestMessage>(makeWire(data));
    ASSERT_TRUE(message);
    ASSERT_TRUE(error);
    auto* unknownError = error->as<fastdiam::UnknownMandatoryAvpError>();
    ASSERT_NE(unknownError, nullptr);
    EXPECT_EQ(unknownError->getAvp().getKey().getCode(), 200U);
    ASSERT_TRUE(message->name.exists());
    EXPECT_EQ(message->name.value()->view(), "alice");
}

TEST(AvpDecoderTests, MessageAndErrorShareArenaOwnership)
{
    std::vector<std::byte> data;
    appendAvp(data, 11U, 0U, u32(7U));
    appendAvp(data, 200U, 0x40U, u32(1U));
    appendAvp(data, 12U, 0U, text("alice"));
    appendAvp(data, 13U, 0U, u32(5U));
    appendAvp(data, 13U, 0U, u32(6U));

    CountingBlockSource source;
    auto [message, error] = fastdiam::decodeMessage<TestMessage>(makeWire(data), source);
    ASSERT_TRUE(message);
    ASSERT_TRUE(error);
    EXPECT_GT(source.getActiveBlocks(), 0U);

    error.reset();
    EXPECT_GT(source.getActiveBlocks(), 0U);
    EXPECT_EQ(message->id.get(), 7U);
    EXPECT_EQ(message->name.value()->view(), "alice");
    message.reset();
    EXPECT_EQ(source.getActiveBlocks(), 0U);

    auto [secondMessage, secondError] = fastdiam::decodeMessage<TestMessage>(makeWire(data), source);
    ASSERT_TRUE(secondMessage);
    ASSERT_TRUE(secondError);
    secondMessage.reset();
    EXPECT_GT(source.getActiveBlocks(), 0U);
    EXPECT_NE(secondError->as<fastdiam::UnknownMandatoryAvpError>(), nullptr);
    secondError.reset();
    EXPECT_EQ(source.getActiveBlocks(), 0U);
}

TEST(AvpDecoderTests, NestedUnknownMandatoryIsRecoverable)
{
    std::vector<std::byte> nested;
    appendAvp(nested, 21U, 0U, u32(42U));
    appendAvp(nested, 200U, 0x40U, u32(1U));
    appendAvp(nested, 22U, 0U, text("inner"));

    std::vector<std::byte> data;
    appendAvp(data, 11U, 0U, u32(7U));
    appendAvp(data, 14U, 0U, nested);
    appendAvp(data, 12U, 0U, text("after"));
    appendAvp(data, 13U, 0U, u32(5U));

    auto [message, error] = fastdiam::decodeMessage<TestMessage>(makeWire(data));
    ASSERT_TRUE(message);
    ASSERT_TRUE(error);
    auto* unknownError = error->as<fastdiam::UnknownMandatoryAvpError>();
    ASSERT_NE(unknownError, nullptr);
    EXPECT_EQ(unknownError->getAvp().getKey().getCode(), 200U);
    ASSERT_TRUE(message->name.exists());
    EXPECT_EQ(message->name.value()->view(), "after");
    EXPECT_EQ(message->numbers.size(), 1U);
}

TEST(AvpDecoderTests, ContinuesAfterInvalidValue)
{
    std::vector<std::byte> data;
    appendAvp(data, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    appendAvp(data, 12U, 0U, text("alice"));
    appendAvp(data, 13U, 0U, u32(5U));
    appendAvp(data, 13U, 0U, u32(6U));

    auto [message, error] = fastdiam::decodeMessage<TestMessage>(makeWire(data));
    ASSERT_TRUE(message);
    ASSERT_TRUE(error);
    EXPECT_NE(error->as<fastdiam::InvalidAvpValueError>(), nullptr);
    ASSERT_TRUE(message->name.exists());
    EXPECT_EQ(message->name.value()->view(), "alice");
    EXPECT_EQ(message->numbers.size(), 2U);
}

TEST(AvpDecoderTests, FieldIndexAbove63UsesWideMask)
{
    std::vector<std::byte> data;
    const auto             flags = static_cast<std::uint8_t>(static_cast<std::uint8_t>(fastdiam::AvpFlag::Mandatory) |
                                                             static_cast<std::uint8_t>(fastdiam::AvpFlag::Vendor));
    appendVendorAvp(data, 3932U, flags, 10415U, u32(1U));

    auto result = fastdiam::decodeMessage<WidePsMessage>(makeWire(data));

    ASSERT_FALSE(result.second);
    ASSERT_TRUE(result.first);
    ASSERT_TRUE(result.first->uniPduCpOnlyFlag.exists());
    EXPECT_EQ(*result.first->uniPduCpOnlyFlag.value(), fastdiam::UniPduCpOnlyFlag::UniPduCpOnly);
}
