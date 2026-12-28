#ifndef FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP
#define FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include <yautils/reflect.hpp>
#include <yautils/staticHash/map.hpp>

#include <fastdiam/core/avp.hpp>

namespace fastdiam
{
namespace details
{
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

[[nodiscard]] constexpr std::uint64_t avpKey(std::uint32_t codeValue, std::uint32_t vendorValue) noexcept
{
    return (static_cast<std::uint64_t>(vendorValue) << 32U) | codeValue;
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
    std::uint64_t mask = 0;
    ((mask |= yautils::FieldType<indices, DataT>::isRequired ? (std::uint64_t {1} << indices) : std::uint64_t {0}),
     ...);
    return mask;
}
}  // namespace details

template <class DataT>
struct AvpSchema
{
    static_assert(GroupedValue<DataT>, "AvpSchema<DataT> requires an aggregate of diameter fields");

    static constexpr std::size_t fieldCount = yautils::fieldsCount<DataT>();
    static_assert(fieldCount <= 64, "AvpSchema mask supports at most 64 fields");
    static constexpr bool hasWildcard =
        fieldCount > 0 and std::is_same_v<typename yautils::FieldType<fieldCount - 1, DataT>::AvpType, RawAvp>;
    static constexpr std::size_t wildcardIndex = fieldCount - 1;
    using Mask                                 = std::uint64_t;

    static constexpr auto fields       = details::makeFieldInfos<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto entries      = details::makeEntries<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto table        = yautils::staticHash::makeMap<entries>();
    static constexpr Mask requiredMask = details::makeRequiredMask<DataT>(std::make_index_sequence<fieldCount> {});
};
}  // namespace fastdiam

#endif
