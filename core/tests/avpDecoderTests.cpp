// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helpers build wire bytes.
#include <fastdiam/core/decode.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <yautils/allocators/blockAllocator.hpp>

namespace
{
constexpr std::uint32_t applicationIdValue = 16777251U;
constexpr std::uint32_t commandCodeValue   = 316U;
constexpr std::uint32_t hopByHopValue      = 0x11223344U;
constexpr std::uint32_t endToEndValue      = 0x55667788U;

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

using TestMessage  = fastdiam::Message<TestData, applicationIdValue, commandCodeValue, fastdiam::MessageType::Request>;
using WrongMessage = fastdiam::Message<TestData, applicationIdValue, commandCodeValue, fastdiam::MessageType::Answer>;

static_assert(fastdiam::GroupedValue<NestedData>);
static_assert(fastdiam::GroupedValue<TestData>);
static_assert(fastdiam::AvpSchema<NestedData>::fieldCount == 2);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(21U, 0U)) != nullptr);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(21U, 0U))->index == 0);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(22U, 0U))->index == 1);
static_assert(fastdiam::AvpSchema<NestedData>::table.find(fastdiam::details::avpKey(23U, 0U)) == nullptr);
static_assert(fastdiam::AvpSchema<NestedData>::requiredMask.test(0));
static_assert(not fastdiam::AvpSchema<NestedData>::requiredMask.test(1));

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

std::vector<std::byte> makeNested(std::uint32_t value, std::string_view textValue, bool withText)
{
    std::vector<std::byte> result;
    appendAvp(result, 21U, 0U, u32(value));
    if (withText)
    {
        appendAvp(result, 22U, 0U, text(textValue));
    }
    return result;
}

std::vector<std::byte> makeData(std::uint32_t idValue = 7U, std::size_t numberCount = 2U, bool withNested = true)
{
    std::vector<std::byte> result;
    appendAvp(result, 11U, 0U, u32(idValue));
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
    store24(std::span(result).subspan(5, 3), commandCodeValue);
    store32(std::span(result).subspan(8, 4), applicationIdValue);
    store32(std::span(result).subspan(12, 4), hopByHopValue);
    store32(std::span(result).subspan(16, 4), endToEndValue);
    std::ranges::copy(data, result.begin() + 20);
    return result;
}
class CountingBlockSource
{
public:
    [[nodiscard]] std::size_t blockSize() const noexcept { return decltype(pool)::blockSize(); }
    [[nodiscard]] std::size_t blockAlignment() const noexcept { return decltype(pool)::blockAlignment(); }
    [[nodiscard]] std::size_t activeBlocks() const noexcept { return activeBlocksValue; }

    [[nodiscard]] void* allocateBlock() noexcept
    {
        auto* block = pool.allocateBlock();
        if (block != nullptr)
        {
            ++activeBlocksValue;
        }
        return block;
    }

    void releaseBlock(void* block) noexcept
    {
        if (block != nullptr)
        {
            --activeBlocksValue;
            pool.releaseBlock(block);
        }
    }

private:
    yautils::allocators::BlockAllocator<4096, 4096, 64> pool;
    std::size_t                                         activeBlocksValue = 0;
};

}  // namespace

int main()
{
    auto wire   = makeWire(makeData());
    auto result = fastdiam::decodeTypedMessage<TestMessage>(wire);
    if (not result.hasValue())
    {
        return 1;
    }
    const auto& message = result.value();
    if (message->id.get() != 7U or not message->name.exists() or message->name.get().view() != "alice")
    {
        return 2;
    }
    if (message->numbers.size() != 2U)
    {
        return 3;
    }
    auto numberIt = message->numbers.begin();
    if (numberIt == message->numbers.end() or numberIt->get() != 5U)
    {
        return 3;
    }
    ++numberIt;
    if (numberIt == message->numbers.end() or numberIt->get() != 6U)
    {
        return 3;
    }
    ++numberIt;
    if (numberIt != message->numbers.end())
    {
        return 3;
    }
    if (not message->nested.exists() or message->nested->value.get() != 42U or
        message->nested->text.get().view() != "inner")
    {
        return 4;
    }
    if (message->nestedList.size() != 2U)
    {
        return 5;
    }
    auto nestedIt = message->nestedList.begin();
    if (nestedIt == message->nestedList.end() or (*nestedIt)->value.get() != 43U or (*nestedIt)->text.exists())
    {
        return 5;
    }
    ++nestedIt;
    if (nestedIt == message->nestedList.end() or (*nestedIt)->text.get().view() != "two")
    {
        return 5;
    }
    ++nestedIt;
    if (nestedIt != message->nestedList.end())
    {
        return 5;
    }
    const auto savedText = message->name.get().view();
    wire.assign(wire.size(), std::byte {0xAA});
    if (savedText != "alice" or message->name.get().view() != "alice")
    {
        return 7;
    }

    std::vector<std::byte> reorderedData;
    appendAvp(reorderedData, 13U, 0U, u32(5U));
    appendAvp(reorderedData, 11U, 0U, u32(7U));
    appendAvp(reorderedData, 12U, 0U, text("ordered"));
    auto reorderedResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(reorderedData));
    if (not reorderedResult.hasValue() or reorderedResult.value()->id.get() != 7U or
        reorderedResult.value()->name.get().view() != "ordered" or reorderedResult.value()->numbers.size() != 1U)
    {
        return 8;
    }

    auto wrongMessage = fastdiam::decodeTypedMessage<WrongMessage>(makeWire(makeData()));
    if (wrongMessage.hasValue() or wrongMessage.error()->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        return 9;
    }

    auto missingData = makeData(7U, 2U, false);
    missingData.erase(missingData.begin(), missingData.begin() + 12);
    auto missingResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(missingData));
    if (missingResult.hasValue())
    {
        return 10;
    }
    auto* missingError = missingResult.error()->as<fastdiam::MissingRequiredAvpError>();
    if (missingError == nullptr or missingError->missing().code() != 11U or missingError->missing().vendor() != 0U)
    {
        return 11;
    }

    auto duplicateData = makeData(7U, 2U, false);
    appendAvp(duplicateData, 12U, 0U, text("again"));
    auto duplicateResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(duplicateData));
    if (not duplicateResult.hasValue() or duplicateResult.value()->name.get().view() != "again")
    {
        return 12;
    }

    auto tooManyResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(makeData(7U, 4U, false)));
    if (not tooManyResult.hasValue() or tooManyResult.value()->numbers.size() != 4U)
    {
        return 14;
    }

    auto tooFewResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(makeData(7U, 0U, false)));
    if (not tooFewResult.hasValue() or not tooFewResult.value()->numbers.empty())
    {
        return 15;
    }

    auto unknownOptionalData = makeData(7U, 2U, false);
    appendAvp(unknownOptionalData, 200U, 0U, u32(1U));
    if (not fastdiam::decodeTypedMessage<TestMessage>(makeWire(unknownOptionalData)).hasValue())
    {
        return 17;
    }

    auto unknownMandatoryData = makeData(7U, 2U, false);
    appendAvp(unknownMandatoryData, 200U, 0x40U, u32(1U));
    auto unknownResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(unknownMandatoryData));
    if (unknownResult.hasValue())
    {
        return 18;
    }
    auto* unknownError = unknownResult.error()->as<fastdiam::UnknownMandatoryAvpError>();
    if (unknownError == nullptr or unknownError->avp().key().code() != 200U)
    {
        return 19;
    }

    std::vector<std::byte> shortIdData;
    appendAvp(shortIdData, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    appendAvp(shortIdData, 12U, 0U, text("alice"));
    appendAvp(shortIdData, 13U, 0U, u32(5U));
    auto shortIdResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(shortIdData));
    if (shortIdResult.hasValue() or shortIdResult.error()->as<fastdiam::InvalidAvpValueError>() == nullptr)
    {
        return 20;
    }

    std::vector<std::byte> badNested;
    appendAvp(badNested, 22U, 0U, text("inner"));
    auto nestedData = makeData(7U, 1U, false);
    appendAvp(nestedData, 14U, 0U, badNested);
    auto nestedResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(nestedData));
    if (nestedResult.hasValue())
    {
        return 21;
    }
    auto* nestedError = nestedResult.error()->as<fastdiam::MissingRequiredAvpError>();
    if (nestedError == nullptr or nestedError->missing().code() != 21U)
    {
        return 22;
    }

    auto made = fastdiam::makeMessage<TestMessage>(0x12345678U, 0x9ABCDEF0U);
    if (not made)
    {
        return 23;
    }
    if (made->nested.exists())
    {
        return 25;
    }
    auto* madeNested = made->nested.operator->();
    if (madeNested == nullptr or not made->nested.exists())
    {
        return 26;
    }
    madeNested->value.set(42U);
    auto* extra = made->numbers.emplaceBack();
    if (extra == nullptr or made->numbers.size() != 1U)
    {
        return 27;
    }
    extra->set(5U);
    auto* extraNested = made->nestedList.emplaceBack();
    if (extraNested == nullptr)
    {
        return 28;
    }
    auto* extraData = extraNested->operator->();
    if (extraData == nullptr)
    {
        return 29;
    }

    // 5.3: malformed AVP length is the first error; Expected holds only the ErrorPtr, never a partial DTO.
    auto badLengthData = makeData();
    store24(std::span(badLengthData).subspan(5, 3), 3U);
    auto badLengthResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(badLengthData));
    if (badLengthResult.hasValue())
    {
        return 30;
    }
    auto* badLengthError = badLengthResult.error()->as<fastdiam::InvalidAvpLengthError>();
    if (badLengthError == nullptr or badLengthError->errorCode() != fastdiam::ErrorCode::InvalidAvpLength)
    {
        return 31;
    }

    // 5.4: decoded fields own arena data and stay valid after the input vector is destroyed.
    {
        CountingBlockSource               source;
        fastdiam::MessagePtr<TestMessage> ownedMessage;
        {
            auto lifetimeWire   = makeWire(makeData());
            auto lifetimeResult = fastdiam::decodeTypedMessage<TestMessage>(lifetimeWire, source);
            if (not lifetimeResult.hasValue())
            {
                return 32;
            }
            ownedMessage = std::move(lifetimeResult.value());
        }
        if (source.activeBlocks() == 0 or message->name.get().view() != "alice" or
            message->nested->text.get().view() != "inner" or message->nestedList.size() != 2U or
            message->numbers.size() != 2U)
        {
            return 33;
        }
        auto retained = ownedMessage;
        ownedMessage.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.activeBlocks() == 0 or retained->name.get().view() != "alice")
        {
            return 34;
        }
        retained.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.activeBlocks() != 0)
        {
            return 35;
        }
    }

    // 5.4: an error keeps the arena alive after input is gone and the message candidate was dropped.
    {
        CountingBlockSource source;
        fastdiam::ErrorPtr  error;
        {
            auto shortIdWire = makeWire(shortIdData);
            auto errorResult = fastdiam::decodeTypedMessage<TestMessage>(shortIdWire, source);
            if (errorResult.hasValue())
            {
                return 36;
            }
            error = std::move(errorResult.error());
        }
        auto* valueError = error->as<fastdiam::InvalidAvpValueError>();
        if (valueError == nullptr or valueError->errorCode() != fastdiam::ErrorCode::InvalidAvpValue or
            valueError->version() != 1U or valueError->avp().key().code() != 11U or source.activeBlocks() == 0)
        {
            return 37;
        }
        auto retained = error;
        error.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.activeBlocks() == 0 or retained->as<fastdiam::InvalidAvpValueError>() == nullptr)
        {
            return 38;
        }
        retained.reset();
        // cppcheck-suppress knownConditionTrueFalse
        if (source.activeBlocks() != 0)
        {
            return 39;
        }
    }

    return 0;
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
