#ifndef FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP
#define FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <yautils/reflect.hpp>
#include <yautils/staticHash/map.hpp>

#include <fastdiam/codec/avp.hpp>

namespace fastdiam
{
inline constexpr std::size_t maxAvpFields = 128;

namespace details
{
struct AvpFieldMask
{
    std::uint64_t low {};
    std::uint64_t high {};

    constexpr void set(std::size_t index) noexcept
    {
        if (index < 64)
        {
            low |= std::uint64_t {1} << index;
        }
        else
        {
            high |= std::uint64_t {1} << (index - 64);
        }
    }

    [[nodiscard]] constexpr bool test(std::size_t index) const noexcept
    {
        return index < 64 ? (low & (std::uint64_t {1} << index)) != 0
                          : (high & (std::uint64_t {1} << (index - 64))) != 0;
    }

    [[nodiscard]] constexpr bool any() const noexcept { return low != 0 or high != 0; }

    [[nodiscard]] friend constexpr AvpFieldMask operator&(AvpFieldMask lhs, AvpFieldMask rhs) noexcept
    {
        return {.low = lhs.low & rhs.low, .high = lhs.high & rhs.high};
    }

    [[nodiscard]] friend constexpr AvpFieldMask operator~(AvpFieldMask value) noexcept
    {
        return {.low = ~value.low, .high = ~value.high};
    }
};

struct AvpFieldInfo
{
    std::uint64_t key {};
    std::uint8_t  flags {};
    std::uint8_t  flagsMask {};
};

struct AvpFieldLookup
{
    std::uint8_t index {};
    std::uint8_t flags {};
    std::uint8_t flagsMask {};
    bool         isRepeated {};
    bool         isGrouped {};
};

[[nodiscard]] constexpr std::uint64_t avpKey(std::uint32_t code, std::uint32_t vendor) noexcept
{
    return (static_cast<std::uint64_t>(vendor) << 32U) | code;
}

[[nodiscard]] constexpr std::uint32_t keyCode(std::uint64_t key) noexcept
{
    return static_cast<std::uint32_t>(key);
}
[[nodiscard]] constexpr std::uint32_t keyVendor(std::uint64_t key) noexcept
{
    return static_cast<std::uint32_t>(key >> 32U);
}

template <std::size_t index, class DataT>
[[nodiscard]] consteval AvpFieldInfo makeFieldInfo() noexcept
{
    using FieldT  = yautils::FieldType<index, DataT>;
    using AvpType = FieldT::AvpType;
    return AvpFieldInfo {
        avpKey(AvpType::code, AvpType::vendor),
        static_cast<std::uint8_t>(AvpType::flags),
        static_cast<std::uint8_t>(AvpType::flagsMask),
    };
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeFieldInfos(std::index_sequence<indices...>) noexcept
{
    return std::array<AvpFieldInfo, sizeof...(indices)> {makeFieldInfo<indices, DataT>()...};
}

template <std::size_t index, class DataT>
[[nodiscard]] consteval AvpFieldLookup makeFieldLookup() noexcept
{
    using FieldT    = yautils::FieldType<index, DataT>;
    const auto info = makeFieldInfo<index, DataT>();
    return AvpFieldLookup {static_cast<std::uint8_t>(index),
                           info.flags,
                           info.flagsMask,
                           FieldT::isRepeated,
                           GroupedValue<typename FieldT::AvpType::ValueType>};
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeEntries(std::index_sequence<indices...>) noexcept
{
    return std::array<std::pair<std::uint64_t, AvpFieldLookup>, sizeof...(indices)> {
        std::pair<std::uint64_t, AvpFieldLookup> {
                                                  makeFieldInfo<indices, DataT>().key,
                                                  makeFieldLookup<indices, DataT>(),
                                                  }
          ...
    };
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeRequiredMask(std::index_sequence<indices...>) noexcept
{
    AvpFieldMask mask;
    ((yautils::FieldType<indices, DataT>::isRequired ? mask.set(indices) : void()), ...);
    return mask;
}
}  // namespace details

template <GroupedValue DataT>
requires(yautils::fieldsCount<DataT>() <= maxAvpFields)
struct AvpSchema
{
    static constexpr std::size_t fieldCount  = yautils::fieldsCount<DataT>();
    static constexpr bool        hasWildcard = []
    {
        if constexpr (fieldCount == 0)
        {
            return false;
        }
        else
        {
            return std::is_same_v<typename yautils::FieldType<fieldCount - 1, DataT>::AvpType, RawAvp>;
        }
    }();
    static constexpr std::size_t wildcardIndex = fieldCount == 0 ? fieldCount : fieldCount - 1;
    using Mask                                 = details::AvpFieldMask;

    static constexpr auto fields       = details::makeFieldInfos<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto entries      = details::makeEntries<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto table        = yautils::staticHash::makeMap<entries>();
    static constexpr Mask requiredMask = details::makeRequiredMask<DataT>(std::make_index_sequence<fieldCount> {});
};
}  // namespace fastdiam

#endif
