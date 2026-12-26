#ifndef FASTDIAM_CORE_AVP_HPP
#define FASTDIAM_CORE_AVP_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include <yautils/reflect.hpp>

namespace yautils::allocators
{
class Arena;
}

namespace fastdiam
{
struct DiameterTypeTag
{
};

template <std::uint32_t codeValue, std::uint32_t vendorValue, class ValueT>
struct Avp : DiameterTypeTag
{
    using ValueType = ValueT;

    static constexpr std::uint32_t code   = codeValue;
    static constexpr std::uint32_t vendor = vendorValue;

    ValueT value {};
};

template <class ValueT>
concept StringValue = std::is_aggregate_v<ValueT> and yautils::fieldsCount<ValueT>() == 1 and
                      std::same_as<yautils::FieldType<0, ValueT>, std::string_view>;

template <class ValueT>
concept OctetStringValue = std::is_aggregate_v<ValueT> and yautils::fieldsCount<ValueT>() == 1 and
                           std::same_as<yautils::FieldType<0, ValueT>, std::span<const std::byte>>;

template <std::uint32_t codeValue, std::uint32_t vendorValue, StringValue ValueT>
struct Avp<codeValue, vendorValue, ValueT> : DiameterTypeTag
{
    using ValueType = ValueT;

    static constexpr std::uint32_t code   = codeValue;
    static constexpr std::uint32_t vendor = vendorValue;

    ValueType                   value {};  // NOLINT(readability-redundant-member-init)
    yautils::allocators::Arena* arena = nullptr;
};

template <std::uint32_t codeValue, std::uint32_t vendorValue, OctetStringValue ValueT>
struct Avp<codeValue, vendorValue, ValueT> : DiameterTypeTag
{
    using ValueType = ValueT;

    static constexpr std::uint32_t code   = codeValue;
    static constexpr std::uint32_t vendor = vendorValue;

    ValueType                   value;
    yautils::allocators::Arena* arena = nullptr;
};

template <std::uint32_t codeValue, std::uint32_t vendorValue, class EnumT>
requires std::is_enum_v<EnumT>
struct Avp<codeValue, vendorValue, EnumT> : DiameterTypeTag
{
    using ValueType      = EnumT;
    using UnderlyingType = std::underlying_type_t<EnumT>;

    static_assert(std::is_same_v<UnderlyingType, std::int32_t> or std::is_same_v<UnderlyingType, std::uint32_t>,
                  "Enumerated AVP underlying type must be int32_t or uint32_t");

    static constexpr std::uint32_t code   = codeValue;
    static constexpr std::uint32_t vendor = vendorValue;

    UnderlyingType value {};

    [[nodiscard]] constexpr ValueType get() const noexcept { return static_cast<ValueType>(value); }
    constexpr void set(ValueType newValue) noexcept { value = static_cast<UnderlyingType>(newValue); }
};

template <class FieldT>
concept DiameterField = std::derived_from<FieldT, DiameterTypeTag>;

namespace details
{
template <class BodyT, std::size_t... indices>
consteval bool fieldsAreDiameter(std::index_sequence<indices...>) noexcept
{
    return (DiameterField<yautils::FieldType<indices, BodyT>> and ...);
}
}  // namespace details

template <class ValueT>
concept GroupedValue = std::is_aggregate_v<ValueT> and
                       details::fieldsAreDiameter<ValueT>(std::make_index_sequence<yautils::fieldsCount<ValueT>()> {});

template <std::uint32_t codeValue, std::uint32_t vendorValue, GroupedValue ValueT>
struct Avp<codeValue, vendorValue, ValueT> : DiameterTypeTag
{
    using ValueType = ValueT;

    static constexpr std::uint32_t code   = codeValue;
    static constexpr std::uint32_t vendor = vendorValue;

    ValueType*                  value = nullptr;
    yautils::allocators::Arena* arena = nullptr;

    [[nodiscard]] ValueType*       operator->() noexcept { return value; }
    [[nodiscard]] const ValueType* operator->() const noexcept { return value; }
    [[nodiscard]] ValueType&       operator*() noexcept { return *value; }
    [[nodiscard]] const ValueType& operator*() const noexcept { return *value; }
};

template <class AvpT>
struct Required : AvpT
{
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr bool isRequired = true;
};

template <class AvpT>
struct Optional : AvpT
{
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr bool isRequired = false;

    bool present = false;

    [[nodiscard]] bool exists() const noexcept { return present; }
    explicit           operator bool() const noexcept { return present; }

    [[nodiscard]] decltype(auto) operator->() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return this->value;
        }
        else
        {
            return &this->value;
        }
    }

    [[nodiscard]] decltype(auto) operator->() const noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return this->value;
        }
        else
        {
            return &this->value;
        }
    }

    [[nodiscard]] decltype(auto) operator*() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return *this->value;
        }
        else
        {
            // NOLINTNEXTLINE(readability-redundant-parentheses): parentheses preserve the reference for decltype(auto).
            return (this->value);
        }
    }

    [[nodiscard]] decltype(auto) operator*() const noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return *this->value;
        }
        else
        {
            // NOLINTNEXTLINE(readability-redundant-parentheses): parentheses preserve the reference for decltype(auto).
            return (this->value);
        }
    }
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
struct Repeated : DiameterTypeTag
{
    static_assert(minValue <= maxValue, "Repeated min must not exceed max");

    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr std::size_t minCount = minValue;
    static constexpr std::size_t maxCount = maxValue;

    std::span<AvpT>             value;
    yautils::allocators::Arena* arena = nullptr;

    [[nodiscard]] constexpr std::size_t size() const noexcept { return value.size(); }
    [[nodiscard]] constexpr bool        empty() const noexcept { return value.empty(); }

    [[nodiscard]] constexpr AvpT& operator[](std::size_t index) noexcept
    {
        return value[index];  // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    }

    [[nodiscard]] constexpr const AvpT& operator[](std::size_t index) const noexcept
    {
        return value[index];  // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    }

    [[nodiscard]] constexpr auto begin() noexcept { return value.begin(); }
    [[nodiscard]] constexpr auto end() noexcept { return value.end(); }
    [[nodiscard]] constexpr auto begin() const noexcept { return value.begin(); }
    [[nodiscard]] constexpr auto end() const noexcept { return value.end(); }
};
}  // namespace fastdiam

#endif
