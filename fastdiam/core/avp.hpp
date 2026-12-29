#ifndef FASTDIAM_CORE_AVP_HPP
#define FASTDIAM_CORE_AVP_HPP

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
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
struct RawAvp
{
    using ValueType = RawAvp;

    static constexpr std::uint32_t code      = 0xFFFFFFFFU;
    static constexpr std::uint32_t vendor    = 0xFFFFFFFFU;
    static constexpr AvpFlag       flags     = AvpFlag::None;
    static constexpr AvpFlag       flagsMask = AvpFlag::None;

    std::uint32_t              avpCode    = 0;
    std::uint32_t              vendorId   = 0;
    std::uint8_t               flagsValue = 0;
    std::span<const std::byte> value;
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

template <class AvpT>
struct AvpTargetDecoder;

[[nodiscard]] inline std::optional<std::span<const std::byte>> copyToArena(yautils::allocators::Arena* arena,
                                                                           std::span<const std::byte>  bytes) noexcept
{
    if (bytes.empty())
    {
        return std::span<const std::byte> {};
    }
    if (arena == nullptr) [[unlikely]]
    {
        return std::nullopt;
    }
    auto* target = arena->allocate(bytes.size(), alignof(std::byte));
    if (target == nullptr) [[unlikely]]
    {
        return std::nullopt;
    }
    std::ranges::copy(bytes, target);
    return std::span<const std::byte> {target, bytes.size()};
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
[[nodiscard]] bool materializeRequiredGroupedField(FieldT& field) noexcept;

template <class DataT>
[[nodiscard]] bool materializeRequiredGroupedData(DataT& data) noexcept;

template <class FieldT>
[[nodiscard]] bool requiredGroupedFieldIsMaterialized(const FieldT& field) noexcept;

template <class DataT>
[[nodiscard]] bool requiredGroupedFieldsMaterialized(const DataT& data) noexcept;

template <class DataT>
[[nodiscard]] bool bindArenaToData(DataT& data, yautils::allocators::Arena* arenaValue) noexcept
{
    if constexpr (std::is_aggregate_v<DataT>)
    {
        yautils::forEachField(data, [&arenaValue](auto&... fields) { (bindArenaToField(fields, arenaValue), ...); });
        return materializeRequiredGroupedData(data);
    }
    return true;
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
    [[nodiscard]] constexpr ValueType*       operator->() noexcept { return &value; }
    [[nodiscard]] constexpr const ValueType* operator->() const noexcept { return &value; }
    [[nodiscard]] constexpr ValueType&       operator*() noexcept { return value; }
    [[nodiscard]] constexpr const ValueType& operator*() const noexcept { return value; }
    [[nodiscard]] constexpr bool             set(const ValueType& newValue) noexcept
    {
        value = newValue;
        return true;
    }

    constexpr      operator ValueType&() noexcept { return value; }
    constexpr      operator const ValueType&() const noexcept { return value; }
    constexpr Avp& operator=(const ValueType& newValue) noexcept
    {
        value = newValue;
        return *this;
    }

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
    [[nodiscard]] ValueType*       operator->() noexcept { return &value; }
    [[nodiscard]] const ValueType* operator->() const noexcept { return &value; }
    [[nodiscard]] ValueType&       operator*() noexcept { return value; }
    [[nodiscard]] const ValueType& operator*() const noexcept { return value; }
    [[nodiscard]] bool             set(const ValueType& newValue) noexcept
    {
        if (arena == nullptr) [[unlikely]]
        {
            return false;
        }
        const auto source = newValue.view();
        if (source.empty())
        {
            value = ValueType {};
            return true;
        }
        const auto bytes =
            std::span<const std::byte> {reinterpret_cast<const std::byte*>(source.data()), source.size()};
        const auto copied = details::copyToArena(arena, bytes);
        if (not copied.has_value()) [[unlikely]]
        {
            return false;
        }
        value = ValueType {
            std::string_view {reinterpret_cast<const char*>(copied->data()), copied->size()},
        };
        return true;
    }

         operator ValueType&() noexcept { return value; }
         operator const ValueType&() const noexcept { return value; }
    Avp& operator=(const ValueType& newValue) noexcept
    {
        static_cast<void>(set(newValue));
        return *this;
    }
    Avp& operator=(std::string_view newValue) noexcept { return *this = ValueType {newValue}; }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    template <class AvpType>
    friend struct details::AvpTargetDecoder;

    void setArenaView(const ValueType& newValue) noexcept { value = newValue; }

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
    [[nodiscard]] ValueType*       operator->() noexcept { return &value; }
    [[nodiscard]] const ValueType* operator->() const noexcept { return &value; }
    [[nodiscard]] ValueType&       operator*() noexcept { return value; }
    [[nodiscard]] const ValueType& operator*() const noexcept { return value; }
    [[nodiscard]] bool             set(const ValueType& newValue) noexcept
    {
        if (arena == nullptr) [[unlikely]]
        {
            return false;
        }
        if (newValue.view().empty())
        {
            value = ValueType {};
            return true;
        }
        const auto copied = details::copyToArena(arena, newValue.view());
        if (not copied.has_value()) [[unlikely]]
        {
            return false;
        }
        value = ValueType {*copied};
        return true;
    }

         operator ValueType&() noexcept { return value; }
         operator const ValueType&() const noexcept { return value; }
    Avp& operator=(const ValueType& newValue) noexcept
    {
        static_cast<void>(set(newValue));
        return *this;
    }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    template <class AvpType>
    friend struct details::AvpTargetDecoder;

    void setArenaView(const ValueType& newValue) noexcept { value = newValue; }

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
    [[nodiscard]] constexpr ValueType*       operator->() noexcept { return &value; }
    [[nodiscard]] constexpr const ValueType* operator->() const noexcept { return &value; }
    [[nodiscard]] constexpr ValueType&       operator*() noexcept { return value; }
    [[nodiscard]] constexpr const ValueType& operator*() const noexcept { return value; }
    [[nodiscard]] constexpr ValueType&       get() noexcept { return value; }
    [[nodiscard]] constexpr bool             set(ValueType newValue) noexcept
    {
        value = newValue;
        return true;
    }

    constexpr      operator ValueType&() noexcept { return value; }
    constexpr      operator const ValueType&() const noexcept { return value; }
    constexpr Avp& operator=(const ValueType& newValue) noexcept
    {
        value = newValue;
        return *this;
    }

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

    [[nodiscard]] ValueType*       value() noexcept { return groupedValue; }
    [[nodiscard]] const ValueType* value() const noexcept { return groupedValue; }

    [[nodiscard]] ValueType* valueOrNew() noexcept
    {
        if (groupedValue == nullptr and arena != nullptr)
        {
            auto* created = arena->create<ValueType>();
            if (created != nullptr and details::bindArenaToData(*created, arena))
            {
                groupedValue = created;
            }
        }
        return groupedValue;
    }

    [[nodiscard]] ValueType*       operator->() noexcept { return valueOrNew(); }
    [[nodiscard]] const ValueType* operator->() const noexcept { return value(); }
    [[nodiscard]] ValueType&       operator*() noexcept { return *valueOrNew(); }
    [[nodiscard]] const ValueType& operator*() const noexcept { return *value(); }

private:
    template <class FieldT>
    friend void details::bindArenaToField(FieldT& field, yautils::allocators::Arena* arenaValue) noexcept;

    void attachArena(yautils::allocators::Arena* arenaValue) noexcept { arena = arenaValue; }

    ValueType*                  groupedValue = nullptr;
    yautils::allocators::Arena* arena        = nullptr;
};

template <class AvpT>
struct Required : AvpT
{
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    using AvpT::operator=;

    static constexpr bool isRequired = true;
    static constexpr bool isRepeated = false;
};

template <class AvpT>
class Optional : public AvpT
{
public:
    using ValueType = AvpT::ValueType;
    using AvpType   = AvpT;

    static constexpr bool isRequired = false;
    static constexpr bool isRepeated = false;

    [[nodiscard]] bool exists() const noexcept { return present; }
    explicit           operator bool() const noexcept { return present; }
    template <class OptionalT>
    friend void details::markOptionalPresent(OptionalT& optional) noexcept;

    void markPresent() noexcept { present = true; }

    [[nodiscard]] ValueType* value() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return static_cast<AvpType&>(*this).value();
        }
        else
        {
            return &AvpType::get();
        }
    }

    [[nodiscard]] const ValueType* value() const noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            return static_cast<const AvpType&>(*this).value();
        }
        else
        {
            return &AvpType::get();
        }
    }

    [[nodiscard]] ValueType* valueOrNew() noexcept
    {
        if constexpr (GroupedValue<ValueType>)
        {
            auto* result = static_cast<AvpType&>(*this).valueOrNew();
            if (result != nullptr)
            {
                present = true;
            }
            return result;
        }
        else
        {
            present = true;
            return &AvpType::get();
        }
    }

    [[nodiscard]] bool set(const ValueType& newValue) noexcept
    requires(not GroupedValue<ValueType>)
    {
        if (not AvpType::set(newValue)) [[unlikely]]
        {
            return false;
        }
        present = true;
        return true;
    }

    Optional& operator=(const ValueType& newValue) noexcept
    requires(not GroupedValue<ValueType>)
    {
        static_cast<void>(set(newValue));
        return *this;
    }

    Optional& operator=(std::string_view newValue) noexcept
    requires StringValue<ValueType>
    {
        static_cast<void>(set(ValueType {newValue}));
        return *this;
    }

    [[nodiscard]] ValueType*       operator->() noexcept { return valueOrNew(); }
    [[nodiscard]] const ValueType* operator->() const noexcept { return value(); }
    [[nodiscard]] ValueType&       operator*() noexcept { return *valueOrNew(); }
    [[nodiscard]] const ValueType& operator*() const noexcept { return *value(); }

private:
    // cppcheck-suppress unusedPrivateFunction
    void get()   = delete;
    bool present = false;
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
    static constexpr bool        isRepeated = true;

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
        if (arena == nullptr) [[unlikely]]
        {
            return nullptr;
        }
        auto* node = arena->create<Node>();
        if (node == nullptr) [[unlikely]]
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
[[nodiscard]] bool details::materializeRequiredGroupedField(FieldT& field) noexcept
{
    if constexpr (requires { FieldT::isRequired; })
    {
        if constexpr (FieldT::isRequired and GroupedValue<typename FieldT::ValueType>)
        {
            return field.operator->() != nullptr;
        }
    }
    return true;
}

template <class DataT>
[[nodiscard]] bool details::materializeRequiredGroupedData(DataT& data) noexcept
{
    bool materialized = true;
    if constexpr (std::is_aggregate_v<DataT>)
    {
        yautils::forEachField(data,
                              [&materialized](auto&... fields)
                              { ((materialized = materializeRequiredGroupedField(fields) and materialized), ...); });
    }
    return materialized;
}

template <class FieldT>
[[nodiscard]] bool details::requiredGroupedFieldIsMaterialized(const FieldT& field) noexcept
{
    if constexpr (requires { FieldT::isRequired; })
    {
        if constexpr (FieldT::isRequired and GroupedValue<typename FieldT::ValueType>)
        {
            return field.operator->() != nullptr;
        }
    }
    return true;
}

template <class DataT>
[[nodiscard]] bool details::requiredGroupedFieldsMaterialized(const DataT& data) noexcept
{
    bool materialized = true;
    if constexpr (std::is_aggregate_v<DataT>)
    {
        yautils::forEachField(data,
                              [&materialized](const auto&... fields)
                              { ((materialized = requiredGroupedFieldIsMaterialized(fields) and materialized), ...); });
    }
    return materialized;
}
}  // namespace fastdiam

#endif
