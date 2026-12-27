// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): test helpers build wire bytes.
#include <fastdiam/core/bodyDecode.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace
{
constexpr std::uint32_t applicationIdValue = 16777251U;
constexpr std::uint32_t commandCodeValue   = 316U;
constexpr std::uint32_t hopByHopValue      = 0x11223344U;
constexpr std::uint32_t endToEndValue      = 0x55667788U;

struct NestedData
{
    fastdiam::Required<fastdiam::Avp<21, 0, fastdiam::Unsigned32>> value;
    fastdiam::Optional<fastdiam::Avp<22, 0, fastdiam::UTF8String>> text;
};

struct BodyData
{
    fastdiam::Required<fastdiam::Avp<11, 0, fastdiam::Unsigned32>>       id;
    fastdiam::Optional<fastdiam::Avp<12, 0, fastdiam::UTF8String>>       name;
    fastdiam::Repeated<fastdiam::Avp<13, 0, fastdiam::Unsigned32>, 1, 3> numbers;
    fastdiam::Optional<fastdiam::Avp<14, 0, NestedData>>                 nested;
    fastdiam::Repeated<fastdiam::Avp<15, 0, NestedData>, 0, 2>           nestedList;
};

using TestMessage  = fastdiam::Message<BodyData, applicationIdValue, commandCodeValue, fastdiam::MessageKind::Request>;
using WrongMessage = fastdiam::Message<BodyData, applicationIdValue, commandCodeValue, fastdiam::MessageKind::Answer>;

static_assert(fastdiam::GroupedValue<NestedData>);
static_assert(fastdiam::GroupedValue<BodyData>);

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

std::vector<std::byte> makeBody(std::uint32_t idValue = 7U, std::size_t numberCount = 2U, bool withNested = true)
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

std::vector<std::byte> makeWire(const std::vector<std::byte>& body, std::uint8_t flags = 0x80U)
{
    const auto             total = static_cast<std::uint32_t>(20U + body.size());
    std::vector<std::byte> result(total, std::byte {});
    result[0] = std::byte {1};
    store24(std::span(result).subspan(1, 3), total);
    result[4] = static_cast<std::byte>(flags);
    store24(std::span(result).subspan(5, 3), commandCodeValue);
    store32(std::span(result).subspan(8, 4), applicationIdValue);
    store32(std::span(result).subspan(12, 4), hopByHopValue);
    store32(std::span(result).subspan(16, 4), endToEndValue);
    std::ranges::copy(body, result.begin() + 20);
    return result;
}
}  // namespace

int main()
{
    auto wire   = makeWire(makeBody());
    auto result = fastdiam::decodeTypedMessage<TestMessage>(wire);
    if (not result.hasValue())
    {
        return 1;
    }
    const auto& message = result.value();
    if (message->id.value != 7U or not message->name.exists() or message->name.value.view() != "alice")
    {
        return 2;
    }
    if (message->numbers.size() != 2U)
    {
        return 3;
    }
    auto numberIt = message->numbers.begin();
    if (numberIt == message->numbers.end() or numberIt->value != 5U)
    {
        return 3;
    }
    ++numberIt;
    if (numberIt == message->numbers.end() or numberIt->value != 6U)
    {
        return 3;
    }
    ++numberIt;
    if (numberIt != message->numbers.end())
    {
        return 3;
    }
    if (not message->nested.exists() or message->nested->value.value != 42U or
        message->nested->text.value.view() != "inner")
    {
        return 4;
    }
    if (message->nestedList.size() != 2U)
    {
        return 5;
    }
    auto nestedIt = message->nestedList.begin();
    if (nestedIt == message->nestedList.end() or (*nestedIt)->value.value != 43U or (*nestedIt)->text.exists())
    {
        return 5;
    }
    ++nestedIt;
    if (nestedIt == message->nestedList.end() or (*nestedIt)->text.value.view() != "two")
    {
        return 5;
    }
    ++nestedIt;
    if (nestedIt != message->nestedList.end())
    {
        return 5;
    }
    if (message->name.arena != message->arena.get() or message->nested.arena != message->arena.get())
    {
        return 6;
    }

    const auto savedText = message->name.value.view();
    wire.assign(wire.size(), std::byte {0xAA});
    if (savedText != "alice" or message->name.value.view() != "alice")
    {
        return 7;
    }

    std::vector<std::byte> reorderedBody;
    appendAvp(reorderedBody, 13U, 0U, u32(5U));
    appendAvp(reorderedBody, 11U, 0U, u32(7U));
    appendAvp(reorderedBody, 12U, 0U, text("ordered"));
    auto reorderedResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(reorderedBody));
    if (not reorderedResult.hasValue() or reorderedResult.value()->id.value != 7U or
        reorderedResult.value()->name.value.view() != "ordered" or reorderedResult.value()->numbers.size() != 1U)
    {
        return 8;
    }

    auto wrongMessage = fastdiam::decodeTypedMessage<WrongMessage>(makeWire(makeBody()));
    if (wrongMessage.hasValue() or wrongMessage.error()->as<fastdiam::UnknownMessageTypeError>() == nullptr)
    {
        return 9;
    }

    auto missingBody = makeBody(7U, 2U, false);
    missingBody.erase(missingBody.begin(), missingBody.begin() + 12);
    auto missingResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(missingBody));
    if (missingResult.hasValue())
    {
        return 10;
    }
    auto* missingError = missingResult.error()->as<fastdiam::MissingRequiredAvpError>();
    if (missingError == nullptr or missingError->missing.code != 11U or missingError->missing.vendor != 0U)
    {
        return 11;
    }

    auto duplicateBody = makeBody(7U, 2U, false);
    appendAvp(duplicateBody, 12U, 0U, text("again"));
    auto duplicateResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(duplicateBody));
    if (duplicateResult.hasValue())
    {
        return 12;
    }
    auto* duplicateError = duplicateResult.error()->as<fastdiam::AvpOccursTooManyTimesError>();
    if (duplicateError == nullptr or duplicateError->avp.key.code != 12U or duplicateError->maximum != 1U)
    {
        return 13;
    }

    auto tooManyResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(makeBody(7U, 4U, false)));
    if (tooManyResult.hasValue() or tooManyResult.error()->as<fastdiam::AvpOccursTooManyTimesError>() == nullptr)
    {
        return 14;
    }

    auto tooFewResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(makeBody(7U, 0U, false)));
    if (tooFewResult.hasValue())
    {
        return 15;
    }
    auto* tooFewError = tooFewResult.error()->as<fastdiam::AvpOccursTooFewTimesError>();
    if (tooFewError == nullptr or tooFewError->key.code != 13U or tooFewError->minimum != 1U or
        tooFewError->actual != 0U)
    {
        return 16;
    }

    auto unknownOptionalBody = makeBody(7U, 2U, false);
    appendAvp(unknownOptionalBody, 200U, 0U, u32(1U));
    if (not fastdiam::decodeTypedMessage<TestMessage>(makeWire(unknownOptionalBody)).hasValue())
    {
        return 17;
    }

    auto unknownMandatoryBody = makeBody(7U, 2U, false);
    appendAvp(unknownMandatoryBody, 200U, 0x40U, u32(1U));
    auto unknownResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(unknownMandatoryBody));
    if (unknownResult.hasValue())
    {
        return 18;
    }
    auto* unknownError = unknownResult.error()->as<fastdiam::UnknownMandatoryAvpError>();
    if (unknownError == nullptr or unknownError->avp.key.code != 200U)
    {
        return 19;
    }

    std::vector<std::byte> shortIdBody;
    appendAvp(shortIdBody, 11U, 0U, std::vector<std::byte> {std::byte {0}, std::byte {1}});
    appendAvp(shortIdBody, 12U, 0U, text("alice"));
    appendAvp(shortIdBody, 13U, 0U, u32(5U));
    auto shortIdResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(shortIdBody));
    if (shortIdResult.hasValue() or shortIdResult.error()->as<fastdiam::InvalidAvpValueError>() == nullptr)
    {
        return 20;
    }

    std::vector<std::byte> badNested;
    appendAvp(badNested, 22U, 0U, text("inner"));
    auto nestedBody = makeBody(7U, 1U, false);
    appendAvp(nestedBody, 14U, 0U, badNested);
    auto nestedResult = fastdiam::decodeTypedMessage<TestMessage>(makeWire(nestedBody));
    if (nestedResult.hasValue())
    {
        return 21;
    }
    auto* nestedError = nestedResult.error()->as<fastdiam::MissingRequiredAvpError>();
    if (nestedError == nullptr or nestedError->missing.code != 21U)
    {
        return 22;
    }

    auto made = fastdiam::makeMessage<TestMessage>(0x12345678U, 0x9ABCDEF0U);
    if (not made)
    {
        return 23;
    }
    if (made->name.arena != made->arena.get())
    {
        return 24;
    }
    if (made->nested.exists())
    {
        return 25;
    }
    auto* madeNested = made->nested.operator->();
    if (madeNested == nullptr or not made->nested.exists() or madeNested->text.arena != made->arena.get())
    {
        return 26;
    }
    madeNested->value.value = 42U;
    auto* extra             = made->numbers.emplaceBack();
    if (extra == nullptr or made->numbers.size() != 1U)
    {
        return 27;
    }
    extra->value      = 5U;
    auto* extraNested = made->nestedList.emplaceBack();
    if (extraNested == nullptr)
    {
        return 28;
    }
    auto* extraData = extraNested->operator->();
    if (extraData == nullptr or extraData->text.arena != made->arena.get())
    {
        return 29;
    }

    return 0;
}
// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
