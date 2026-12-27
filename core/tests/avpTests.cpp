#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/header.hpp>
#include <fastdiam/core/wireTypes.hpp>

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
static_assert(TestRequired::isRequired);
static_assert(not TestOptional::isRequired);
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

int main()
{
    TestRequired required {};
    required.set(10);
    assert(required.get() == 10);

    TestOptional optional {};
    assert(not optional.exists());
    assert(not static_cast<bool>(optional));
    optional.set(20);
    fastdiam::details::markOptionalPresent(optional);
    assert(optional.exists());
    assert(static_cast<bool>(optional));
    assert(*optional == 20);
    const TestOptional& constOptional = optional;
    assert(*constOptional == 20);

    TestEnumOptional enumOptional {};
    enumOptional.set(TestEnum::Two);
    fastdiam::details::markOptionalPresent(enumOptional);
    assert(enumOptional.exists());
    assert(*enumOptional == TestEnum::Two);
    assert(enumOptional.operator->() != nullptr);
    assert(*enumOptional.operator->() == TestEnum::Two);
    const TestEnumOptional& constEnumOptional = enumOptional;
    assert(*constEnumOptional == TestEnum::Two);
    assert(*constEnumOptional.operator->() == TestEnum::Two);

    TestUtf8Avp text {};
    assert(text.get().empty());
    text.set(fastdiam::UTF8String {"hello"});
    assert(text.get().view() == "hello");

    constexpr std::byte bytes[] {std::byte {1}, std::byte {2}};
    TestOctetAvp        octets {};
    octets.set(fastdiam::OctetString {bytes});
    assert(octets.get().size() == 2);

    auto arena = yautils::allocators::makeArena();
    assert(arena);

    TestGroupData groupData {};
    groupData.first.set(7);
    TestGroupAvp group {};
    assert(group.operator->() == nullptr);
    fastdiam::details::bindArenaToField(group, arena.get());
    auto* groupValue = group.operator->();
    assert(groupValue != nullptr and group.operator->() == groupValue);
    groupValue->first.set(7);
    assert(groupValue->first.get() == 7);

    TestRepeated repeated {arena.get()};
    assert(repeated.empty());
    auto* first  = repeated.emplaceBack();
    auto* second = repeated.emplaceBack();
    assert(first != nullptr and second != nullptr);
    first->set(11);
    second->set(22);
    assert(repeated.size() == 2);
    assert(repeated.front() == first);
    assert(repeated.begin()->get() == 11);
    const auto repeatedSum = std::accumulate(repeated.begin(),
                                             repeated.end(),
                                             std::uint32_t {},
                                             [](std::uint32_t sum, const auto& item) { return sum + item.get(); });
    assert(repeatedSum == 33);

    groupData.repeated = std::move(repeated);
    assert(groupData.repeated.size() == 2);

    const TestRepeated& constRepeated = groupData.repeated;
    assert(constRepeated.front() != nullptr and constRepeated.front()->get() == 11U);
    assert(constRepeated.begin()->get() == 11U);
    const auto constRepeatedSum = std::accumulate(constRepeated.begin(),
                                                  constRepeated.end(),
                                                  std::uint32_t {},
                                                  [](std::uint32_t sum, const auto& item) { return sum + item.get(); });
    assert(constRepeatedSum == 33U);

    TestGroupAvp lazyGroup {};
    assert(lazyGroup.operator->() == nullptr);
    fastdiam::details::bindArenaToField(lazyGroup, arena.get());
    auto* lazyData = lazyGroup.operator->();
    assert(lazyData != nullptr and lazyGroup.operator->() == lazyData);
    assert(lazyData->repeated.empty());
    auto* lazyNode = lazyData->repeated.emplaceBack();
    assert(lazyNode != nullptr);
    assert(lazyData->repeated.size() == 1U);

    fastdiam::DiamHeader header {1U, 0x80U, 0U, 0U, 0U, 0U};
    assert(header.hasFlag(fastdiam::CommandFlag::Request));
    assert(not header.hasFlag(fastdiam::CommandFlag::Error));
    return 0;
}
