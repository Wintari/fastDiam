#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/header.hpp>
#include <fastdiam/core/wireTypes.hpp>
#include <gtest/gtest.h>

#include <yautils/allocators/arena.hpp>

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

using TestAvp      = fastdiam::Avp<1234, 5678, std::uint32_t, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;
using TestRequired = fastdiam::Required<TestAvp>;
using TestOptional = fastdiam::Optional<TestAvp>;
using TestUtf8Avp  = fastdiam::Avp<42, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;
using TestOctetAvp = fastdiam::Avp<43, 0, fastdiam::OctetString, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;
using TestRepeated = fastdiam::
    Repeated<fastdiam::Avp<3, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>, 0, 3>;

enum class TestEnum : std::uint32_t  // NOLINT(performance-enum-size): matches the 32-bit wire enum
{
    Zero = 0,
    One  = 1,
    Two  = 2,
};

using TestEnumAvp      = fastdiam::Avp<1235, 0, TestEnum, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;
using TestEnumOptional = fastdiam::Optional<TestEnumAvp>;

template <class OptionalT>
concept HasGetAccessor = requires(OptionalT& optional) { optional.get(); };

struct TestGroupData
{
    fastdiam::Required<fastdiam::Avp<1, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        first;
    fastdiam::Optional<fastdiam::Avp<2, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
                 second;
    TestRepeated repeated;
};

using TestGroupAvp = fastdiam::Avp<44, 0, TestGroupData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

static_assert(TestAvp::code == 1234);
static_assert(TestAvp::vendor == 5678);
static_assert(std::is_same_v<TestAvp::ValueType, std::uint32_t>);
static_assert(std::is_same_v<TestRequired::AvpType, TestAvp>);
static_assert(std::is_same_v<TestOptional::AvpType, TestAvp>);
static_assert(std::is_convertible_v<TestAvp, std::uint32_t>);
static_assert(std::is_convertible_v<TestRequired, std::uint32_t>);
static_assert(std::is_convertible_v<TestOptional, std::uint32_t>);
static_assert(std::is_assignable_v<TestAvp&, std::uint32_t>);
static_assert(std::is_assignable_v<TestRequired&, std::uint32_t>);
static_assert(std::is_assignable_v<TestOptional&, std::uint32_t>);
static_assert(std::is_convertible_v<std::string_view, fastdiam::UTF8String>);
static_assert(std::is_convertible_v<std::string_view, fastdiam::DiameterIdentity>);
static_assert(std::is_convertible_v<std::string_view, fastdiam::DiameterURI>);
static_assert(std::is_convertible_v<std::string_view, fastdiam::IPFilterRule>);
static_assert(std::is_convertible_v<std::span<const std::byte>, fastdiam::OctetString>);
static_assert(std::is_convertible_v<std::uint32_t, fastdiam::Time>);
static_assert(not std::is_assignable_v<TestGroupAvp&, TestGroupData>);
static_assert(not std::is_convertible_v<TestGroupAvp, TestGroupData>);
static_assert(TestRequired::isRequired);
static_assert(not TestOptional::isRequired);
static_assert(not TestRequired::isRepeated);
static_assert(not TestOptional::isRepeated);
static_assert(TestRepeated::isRepeated);
static_assert(not HasGetAccessor<TestOptional>);
static_assert(not HasGetAccessor<TestEnumOptional>);
static_assert(requires(TestOptional& optional) {
                  optional.value();
                  optional.valueOrNew();
              });
static_assert(sizeof(TestRequired) == sizeof(TestAvp));
static_assert(std::is_same_v<decltype(std::declval<TestEnumAvp&>().get()), TestEnum&>);
static_assert(std::is_same_v<decltype(std::declval<const TestEnumAvp&>().get()), const TestEnum&>);
static_assert(std::is_same_v<decltype(std::declval<TestEnumOptional&>().operator->()), TestEnum*>);
static_assert(std::is_same_v<decltype(std::declval<const TestEnumOptional&>().operator->()), const TestEnum*>);
static_assert(std::is_same_v<decltype(*std::declval<TestEnumOptional&>()), TestEnum&>);
static_assert(std::is_same_v<decltype(*std::declval<const TestEnumOptional&>()), const TestEnum&>);
static_assert(std::is_same_v<TestUtf8Avp::ValueType, fastdiam::UTF8String>);
static_assert(std::is_same_v<TestOctetAvp::ValueType, fastdiam::OctetString>);
static_assert(fastdiam::StringValue<fastdiam::UTF8String>);
static_assert(fastdiam::StringValue<fastdiam::DiameterIdentity>);
static_assert(fastdiam::StringValue<fastdiam::DiameterURI>);
static_assert(fastdiam::StringValue<fastdiam::IPFilterRule>);
static_assert(not fastdiam::StringValue<fastdiam::OctetString>);
static_assert(not fastdiam::StringValue<std::string_view>);
static_assert(std::derived_from<TestAvp, fastdiam::DiameterTypeTag>);
static_assert(std::derived_from<TestUtf8Avp, fastdiam::DiameterTypeTag>);
static_assert(std::derived_from<TestOctetAvp, fastdiam::DiameterTypeTag>);
static_assert(std::derived_from<TestGroupAvp, fastdiam::DiameterTypeTag>);
static_assert(std::derived_from<TestRequired, fastdiam::DiameterTypeTag>);
static_assert(std::derived_from<TestOptional, fastdiam::DiameterTypeTag>);
static_assert(fastdiam::DiameterField<fastdiam::Required<
                  fastdiam::Avp<1, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>>);
static_assert(fastdiam::DiameterField<fastdiam::Optional<
                  fastdiam::Avp<2, 0, fastdiam::UTF8String, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>>);
static_assert(fastdiam::DiameterField<TestRepeated>);
static_assert(std::derived_from<TestRepeated, fastdiam::DiameterTypeTag>);
static_assert(TestRepeated::minCount == 0);
static_assert(TestRepeated::maxCount == 3);
static_assert(
    std::is_same_v<TestRepeated::AvpType,
                   fastdiam::Avp<3, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>);
static_assert(std::is_same_v<TestRepeated::ValueType, std::uint32_t>);
static_assert(fastdiam::GroupedValue<TestGroupData>);
static_assert(not fastdiam::GroupedValue<fastdiam::UTF8String>);
static_assert(not fastdiam::GroupedValue<fastdiam::Address>);
static_assert(std::is_same_v<TestGroupAvp::ValueType, TestGroupData>);
static_assert(fastdiam::OctetStringValue<fastdiam::OctetString>);
static_assert(not fastdiam::OctetStringValue<fastdiam::UTF8String>);
static_assert(fastdiam::diamHeaderSize == 20);
static_assert(fastdiam::diameterVersion == 1);

TEST(AvpTests, All)
{
    auto arena = yautils::allocators::Arena::create();
    ASSERT_TRUE(arena);

    TestRequired required {};
    ASSERT_TRUE(required.set(10));
    ASSERT_TRUE(required.get() == 10);

    TestOptional optional {};
    ASSERT_TRUE(not optional.exists());
    ASSERT_TRUE(not static_cast<bool>(optional));
    ASSERT_TRUE(optional.set(20));
    ASSERT_TRUE(optional.exists());
    ASSERT_TRUE(static_cast<bool>(optional));
    ASSERT_TRUE(*optional == 20);
    const TestOptional& constOptional = optional;
    ASSERT_TRUE(*constOptional == 20);

    TestEnumOptional enumOptional {};
    ASSERT_TRUE(enumOptional.set(TestEnum::Two));
    ASSERT_TRUE(enumOptional.exists());
    ASSERT_TRUE(*enumOptional == TestEnum::Two);
    ASSERT_TRUE(enumOptional.operator->() != nullptr);
    ASSERT_TRUE(*enumOptional.operator->() == TestEnum::Two);
    const TestEnumOptional& constEnumOptional = enumOptional;
    ASSERT_TRUE(*constEnumOptional == TestEnum::Two);
    ASSERT_TRUE(*constEnumOptional.operator->() == TestEnum::Two);

    TestUtf8Avp unboundText {};
    ASSERT_FALSE(unboundText.set(fastdiam::UTF8String {"x"}));
    ASSERT_TRUE(unboundText.get().empty());

    fastdiam::Optional<TestUtf8Avp> unboundOptional {};
    ASSERT_FALSE(unboundOptional.set(fastdiam::UTF8String {"x"}));
    ASSERT_FALSE(unboundOptional.exists());

    TestUtf8Avp text {};
    ASSERT_TRUE(text.get().empty());
    fastdiam::details::bindArenaToField(text, arena.get());
    char textSource[] = "hello";
    ASSERT_TRUE(text.set(fastdiam::UTF8String {
        std::string_view {textSource, 5}
    }));
    textSource[0] = 'X';
    ASSERT_TRUE(textSource[0] == 'X');
    ASSERT_TRUE(text.get().view() == "hello");
    ASSERT_TRUE(text.set(fastdiam::UTF8String {}));
    ASSERT_TRUE(text.get().empty());

    std::byte    bytes[] {std::byte {1}, std::byte {2}};
    TestOctetAvp octets {};
    fastdiam::details::bindArenaToField(octets, arena.get());
    ASSERT_TRUE(octets.set(fastdiam::OctetString {bytes}));
    bytes[0] = std::byte {9};
    ASSERT_TRUE(bytes[0] == std::byte {9});
    ASSERT_TRUE(octets.get().size() == 2);
    ASSERT_TRUE(octets.get().view().front() == std::byte {1});
    TestGroupData groupData {};
    ASSERT_TRUE(groupData.first.set(7));
    TestGroupAvp group {};
    ASSERT_TRUE(group.operator->() == nullptr);
    fastdiam::details::bindArenaToField(group, arena.get());
    auto* groupValue = group.operator->();
    ASSERT_TRUE(groupValue != nullptr and group.operator->() == groupValue);
    ASSERT_TRUE(groupValue->first.set(7));
    ASSERT_TRUE(groupValue->first.get() == 7);

    TestRepeated repeated {arena.get()};
    ASSERT_TRUE(repeated.empty());
    auto* first  = repeated.emplaceBack();
    auto* second = repeated.emplaceBack();
    ASSERT_TRUE(first != nullptr and second != nullptr);
    ASSERT_TRUE(first->set(11));
    ASSERT_TRUE(second->set(22));
    ASSERT_TRUE(repeated.size() == 2);
    ASSERT_TRUE(repeated.front() == first);
    ASSERT_TRUE(repeated.begin()->get() == 11);
    const auto repeatedSum = std::accumulate(repeated.begin(),
                                             repeated.end(),
                                             std::uint32_t {},
                                             [](std::uint32_t sum, const auto& item) { return sum + item.get(); });
    ASSERT_TRUE(repeatedSum == 33);

    groupData.repeated = std::move(repeated);
    ASSERT_TRUE(groupData.repeated.size() == 2);

    const TestRepeated& constRepeated = groupData.repeated;
    ASSERT_TRUE(constRepeated.front() != nullptr and constRepeated.front()->get() == 11U);
    ASSERT_TRUE(constRepeated.begin()->get() == 11U);
    const auto constRepeatedSum = std::accumulate(constRepeated.begin(),
                                                  constRepeated.end(),
                                                  std::uint32_t {},
                                                  [](std::uint32_t sum, const auto& item) { return sum + item.get(); });
    ASSERT_TRUE(constRepeatedSum == 33U);

    TestGroupAvp lazyGroup {};
    ASSERT_TRUE(lazyGroup.operator->() == nullptr);
    fastdiam::details::bindArenaToField(lazyGroup, arena.get());
    auto* lazyData = lazyGroup.operator->();
    ASSERT_TRUE(lazyData != nullptr and lazyGroup.operator->() == lazyData);
    ASSERT_TRUE(lazyData->repeated.empty());
    auto* lazyNode = lazyData->repeated.emplaceBack();
    ASSERT_TRUE(lazyNode != nullptr);
    ASSERT_TRUE(lazyData->repeated.size() == 1U);

    fastdiam::DiamHeader header {1U, 0x80U, 0U, 0U, 0U, 0U};
    ASSERT_TRUE(header.hasFlag(fastdiam::CommandFlag::Request));
    ASSERT_TRUE(not header.hasFlag(fastdiam::CommandFlag::Error));
}

TEST(AvpTests, ImplicitConversions)
{
    auto arena = yautils::allocators::Arena::create();
    ASSERT_TRUE(arena);

    TestRequired required {};
    required                         = 11U;
    const std::uint32_t readRequired = required;
    ASSERT_TRUE(readRequired == 11U);
    TestAvp& requiredBaseRef = (required = 12U);
    ASSERT_TRUE(&requiredBaseRef == static_cast<TestAvp*>(&required));
    const TestRequired& constRequired = required;
    ASSERT_TRUE(static_cast<std::uint32_t>(constRequired) == 12U);

    TestOptional optional {};
    ASSERT_FALSE(optional.exists());
    optional = 21U;
    ASSERT_TRUE(optional.exists());
    ASSERT_TRUE(static_cast<std::uint32_t>(optional) == 21U);

    TestEnumOptional enumOptional {};
    enumOptional = TestEnum::Two;
    ASSERT_TRUE(enumOptional.exists());
    ASSERT_TRUE(static_cast<TestEnum>(enumOptional) == TestEnum::Two);

    TestUtf8Avp text {};
    fastdiam::details::bindArenaToField(text, arena.get());
    text = std::string_view {"hello"};
    ASSERT_TRUE(text.get().view() == "hello");
    text = "world";
    ASSERT_TRUE(text.get().view() == "world");

    std::byte    octetBytes[] {std::byte {1}, std::byte {2}};
    TestOctetAvp octets {};
    fastdiam::details::bindArenaToField(octets, arena.get());
    octets = std::span<const std::byte> {octetBytes, 2};
    ASSERT_TRUE(octets.get().view().size() == 2U and octets.get().view().front() == std::byte {1});

    fastdiam::UTF8String implicitText = std::string_view {"x"};
    ASSERT_TRUE(implicitText.view() == "x");
    fastdiam::Time implicitTime = 123U;
    ASSERT_TRUE(implicitTime.getSecondsSince1900() == 123U);

    TestUtf8Avp unboundText {};
    unboundText.get() = fastdiam::UTF8String {std::string_view {"old"}};
    unboundText       = std::string_view {"new"};
    ASSERT_TRUE(unboundText.get().view() == "old");

    fastdiam::Optional<TestUtf8Avp> unboundOptional {};
    unboundOptional = std::string_view {"x"};
    ASSERT_FALSE(unboundOptional.exists());
}
