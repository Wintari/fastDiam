#ifndef FASTDIAM_CORE_AVP_HPP
#define FASTDIAM_CORE_AVP_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include <fastdiam/core/wireTypes.hpp>
#include <yautils/allocators/arena.hpp>
#include <yautils/intrusiveContainers/list.hpp>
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

template <class FieldT>
concept DiameterField = std::derived_from<FieldT, DiameterTypeTag>;

namespace details
{
template <class DataT, std::size_t... indices>
consteval bool fieldsAreDiameter(std::index_sequence<indices...>) noexcept
{
    return (DiameterField<yautils::FieldType<indices, DataT>> and ...);
}

template <class FieldT>
void bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept
{
    if constexpr (requires { field.attachArena(arenaValue); })
    {
        field.attachArena(arenaValue);
    }
}

template <class OptionalT>
void markOptionalPresent(OptionalT& optional) noexcept
{
    optional.markPresent();
}

template <class FieldT>
void materializeRequiredGroupedField(FieldT& field) noexcept;

template <class DataT>
void materializeRequiredGroupedData(DataT& data) noexcept;

template <class DataT>
void bindArenaToData(DataT& data, yautils::allocators::Arena* arenaValue) noexcept
{
    if constexpr (std::is_aggregate_v<DataT>)
    {
        yautils::forEachField(data, [&arenaValue](auto&... fields) { (bindArenaToField(fields, arenaValue), ...); });
        materializeRequiredGroupedData(data);
    }
}
}  // namespace details

template <std::uint32_t codeValue, std::uint32_t vendorValue, class ValueT, AvpFlag flagsValue, AvpFlag flagsMaskValue>
class Avp : public DiameterTypeTag
{
public:
    using ValueType = ValueT;

    static constexpr std::uint32_t code      = codeValue;
    static constexpr std::uint32_t vendor    = vendorValue;
    static constexpr AvpFlag       flags     = flagsValue;
    static constexpr AvpFlag       flagsMask = flagsMaskValue;

    [[nodiscard]] constexpr ValueType&       get() noexcept { return value; }
    [[nodiscard]] constexpr const ValueType& get() const noexcept { return value; }
    constexpr void                           set(const ValueType& newValue) noexcept { value = newValue; }

private:
    ValueT value {};
};

template <class ValueT>
concept StringValue = std::derived_from<ValueT, StringValueTag>;

template <class ValueT>
concept OctetStringValue = std::derived_from<ValueT, OctetStringValueTag>;

template <std::uint32_t codeValue,
          std::uint32_t vendorValue,
          StringValue   ValueT,
          AvpFlag       flagsValue,
          AvpFlag       flagsMaskValue>
class Avp<codeValue, vendorValue, ValueT, flagsValue, flagsMaskValue> : public DiameterTypeTag
{
public:
    using ValueType = ValueT;

    static constexpr std::uint32_t code      = codeValue;
    static constexpr std::uint32_t vendor    = vendorValue;
    static constexpr AvpFlag       flags     = flagsValue;
    static constexpr AvpFlag       flagsMask = flagsMaskValue;

    [[nodiscard]] ValueType&       get() noexcept { return value; }
    [[nodiscard]] const ValueType& get() const noexcept { return value; }
    void                           set(const ValueType& newValue) noexcept { value = newValue; }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    void attachArena(yautils::allocators::Arena* arenaValue) noexcept { arena = arenaValue; }

    ValueType                   value {};  // NOLINT(readability-redundant-member-init)
    yautils::allocators::Arena* arena = nullptr;
};

template <std::uint32_t    codeValue,
          std::uint32_t    vendorValue,
          OctetStringValue ValueT,
          AvpFlag          flagsValue,
          AvpFlag          flagsMaskValue>
class Avp<codeValue, vendorValue, ValueT, flagsValue, flagsMaskValue> : public DiameterTypeTag
{
public:
    using ValueType = ValueT;

    static constexpr std::uint32_t code      = codeValue;
    static constexpr std::uint32_t vendor    = vendorValue;
    static constexpr AvpFlag       flags     = flagsValue;
    static constexpr AvpFlag       flagsMask = flagsMaskValue;

    [[nodiscard]] ValueType&       get() noexcept { return value; }
    [[nodiscard]] const ValueType& get() const noexcept { return value; }
    void                           set(const ValueType& newValue) noexcept { value = newValue; }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    void attachArena(yautils::allocators::Arena* arenaValue) noexcept { arena = arenaValue; }

    ValueType                   value;
    yautils::allocators::Arena* arena = nullptr;
};

template <std::uint32_t codeValue, std::uint32_t vendorValue, class EnumT, AvpFlag flagsValue, AvpFlag flagsMaskValue>
requires std::is_enum_v<EnumT>
class Avp<codeValue, vendorValue, EnumT, flagsValue, flagsMaskValue> : public DiameterTypeTag
{
public:
    using ValueType      = EnumT;
    using UnderlyingType = std::underlying_type_t<EnumT>;

    static_assert(std::is_same_v<UnderlyingType, std::int32_t> or std::is_same_v<UnderlyingType, std::uint32_t>,
                  "Enumerated AVP underlying type must be int32_t or uint32_t");

    static constexpr std::uint32_t code      = codeValue;
    static constexpr std::uint32_t vendor    = vendorValue;
    static constexpr AvpFlag       flags     = flagsValue;
    static constexpr AvpFlag       flagsMask = flagsMaskValue;

    [[nodiscard]] constexpr const ValueType& get() const noexcept { return value; }
    [[nodiscard]] constexpr ValueType&       get() noexcept { return value; }
    constexpr void                           set(ValueType newValue) noexcept { value = newValue; }

private:
    // Fixed-underlying enums admit every underlying value, including 0 without an enumerator.
    // NOLINTNEXTLINE(bugprone-invalid-enum-default-initialization)
    ValueType value {};
};

template <class ValueT>
concept GroupedValue = std::is_aggregate_v<ValueT> and
                       details::fieldsAreDiameter<ValueT>(std::make_index_sequence<yautils::fieldsCount<ValueT>()> {});

template <std::uint32_t codeValue,
          std::uint32_t vendorValue,
          GroupedValue  ValueT,
          AvpFlag       flagsValue,
          AvpFlag       flagsMaskValue>
class Avp<codeValue, vendorValue, ValueT, flagsValue, flagsMaskValue> : public DiameterTypeTag
{
public:
    using ValueType = ValueT;

    static constexpr std::uint32_t code      = codeValue;
    static constexpr std::uint32_t vendor    = vendorValue;
    static constexpr AvpFlag       flags     = flagsValue;
    static constexpr AvpFlag       flagsMask = flagsMaskValue;

    [[nodiscard]] ValueType* operator->() noexcept
    {
        if (value == nullptr and arena != nullptr)
        {
            value = arena->create<ValueType>();
            if (value != nullptr)
            {
                details::bindArenaToData(*value, arena);
            }
        }
        return value;
    }

    [[nodiscard]] const ValueType* operator->() const noexcept { return value; }
    [[nodiscard]] ValueType&       operator*() noexcept { return *operator->(); }
    [[nodiscard]] const ValueType& operator*() const noexcept { return *value; }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    void attachArena(yautils::allocators::Arena* arenaValue) noexcept { arena = arenaValue; }

    ValueType*                  value = nullptr;
    yautils::allocators::Arena* arena = nullptr;
};

template <class AvpT>
struct Required : AvpT
{
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr bool isRequired = true;
};

template <class AvpT>
class Optional : public AvpT
{
public:
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr bool isRequired = false;

    [[nodiscard]] bool exists() const noexcept { return present; }
    explicit           operator bool() const noexcept { return present; }
    template <class OptionalT>
    friend void details::markOptionalPresent(OptionalT& optional) noexcept;

    void markPresent() noexcept { present = true; }

private:
    bool present = false;

public:
    [[nodiscard]] decltype(auto) operator->() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            auto* result = static_cast<AvpType&>(*this).operator->();
            if (result != nullptr)
            {
                present = true;
            }
            return result;
        }
        else
        {
            return &this->get();
        }
    }

    [[nodiscard]] decltype(auto) operator->() const noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return static_cast<const AvpType&>(*this).operator->();
        }
        else
        {
            return &this->get();
        }
    }

    [[nodiscard]] decltype(auto) operator*() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return *operator->();
        }
        else
        {
            return this->get();
        }
    }

    [[nodiscard]] decltype(auto) operator*() const noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return *static_cast<const AvpType&>(*this).operator->();
        }
        else
        {
            return this->get();
        }
    }
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
class Repeated : public DiameterTypeTag
{
    static_assert(minValue <= maxValue, "Repeated min must not exceed max");

    class Node final : public AvpT, public yautils::intrusive::Link<Node>
    {
    };

    using NodeList = yautils::intrusive::List<Node>;

public:
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr std::size_t minCount   = minValue;
    static constexpr std::size_t maxCount   = maxValue;
    static constexpr bool        isRequired = false;

    Repeated() noexcept = default;
    explicit Repeated(yautils::allocators::Arena* arenaValue) noexcept : arena(arenaValue) {}

    class Iterator final
    {
    public:
        Iterator() noexcept = default;

        [[nodiscard]] AvpT& operator*() const noexcept { return *current; }
        [[nodiscard]] AvpT* operator->() const noexcept { return current; }

        Iterator& operator++() noexcept
        {
            if (current != nullptr)
            {
                current = list->nextOf(current);
            }
            return *this;
        }

        [[nodiscard]] friend bool operator==(const Iterator& left, const Iterator& right) noexcept
        {
            return left.current == right.current;
        }

    private:
        Iterator(Node* currentValue, NodeList* listValue) noexcept : current(currentValue), list(listValue) {}

        Node*     current = nullptr;
        NodeList* list    = nullptr;

        friend class Repeated;
    };

    class ConstIterator final
    {
    public:
        ConstIterator() noexcept = default;

        [[nodiscard]] const AvpT& operator*() const noexcept { return *current; }
        [[nodiscard]] const AvpT* operator->() const noexcept { return current; }

        ConstIterator& operator++() noexcept
        {
            if (current != nullptr)
            {
                current = list->nextOf(current);
            }
            return *this;
        }

        [[nodiscard]] friend bool operator==(const ConstIterator& left, const ConstIterator& right) noexcept
        {
            return left.current == right.current;
        }

    private:
        ConstIterator(const Node* currentValue, const NodeList* listValue) noexcept
            : current(currentValue)
            , list(listValue)
        {
        }

        const Node*     current = nullptr;
        const NodeList* list    = nullptr;

        friend class Repeated;
    };

    [[nodiscard]] std::size_t size() const noexcept { return values.size(); }
    [[nodiscard]] bool        empty() const noexcept { return values.empty(); }

    [[nodiscard]] AvpT*       front() noexcept { return values.front(); }
    [[nodiscard]] const AvpT* front() const noexcept { return values.front(); }

    [[nodiscard]] Iterator begin() noexcept { return Iterator {values.front(), &values}; }
    // cppcheck-suppress functionStatic
    [[nodiscard]] Iterator end() noexcept { return {}; }

    [[nodiscard]] ConstIterator begin() const noexcept { return ConstIterator {values.front(), &values}; }
    // cppcheck-suppress functionStatic
    [[nodiscard]] ConstIterator end() const noexcept { return {}; }

    [[nodiscard]] AvpT* emplaceBack() noexcept
    {
        if (arena == nullptr)
        {
            return nullptr;
        }
        auto* node = arena->create<Node>();
        if (node == nullptr)
        {
            return nullptr;
        }
        details::bindArenaToField(*node, arena);
        values.pushBack(node);
        return node;
    }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    void attachArena(yautils::allocators::Arena* arenaValue) noexcept { arena = arenaValue; }

    NodeList                    values {};
    yautils::allocators::Arena* arena = nullptr;
};

template <class FieldT>
void details::materializeRequiredGroupedField(FieldT& field) noexcept
{
    if constexpr (requires { FieldT::isRequired; })
    {
        if constexpr (FieldT::isRequired and GroupedValue<typename FieldT::ValueType>)
        {
            static_cast<void>(field.operator->());
        }
    }
}

template <class DataT>
void details::materializeRequiredGroupedData(DataT& data) noexcept
{
    if constexpr (std::is_aggregate_v<DataT>)
    {
        yautils::forEachField(data, [](auto&... fields) { (materializeRequiredGroupedField(fields), ...); });
    }
}
}  // namespace fastdiam

#endif
