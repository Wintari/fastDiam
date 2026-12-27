#ifndef FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP
#define FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP

#include <array>
#include <cstddef>
#include <cstdint>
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
    std::size_t   index {};
    std::uint64_t key {};
    AvpFieldKind  kind {};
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
    return AvpFieldInfo {index, avpKey(AvpType::code, AvpType::vendor), FieldT::kind};
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeFieldInfos(std::index_sequence<indices...>) noexcept
{
    return std::array<AvpFieldInfo, sizeof...(indices)> {makeFieldInfo<indices, DataT>()...};
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeEntries(std::index_sequence<indices...>) noexcept
{
    return std::array<std::pair<std::uint64_t, std::size_t>, sizeof...(indices)> {
        std::pair<std::uint64_t, std::size_t> {makeFieldInfo<indices, DataT>().key, indices}
          ...
    };
}
}  // namespace details

template <class DataT>
struct AvpSchema
{
    static_assert(GroupedValue<DataT>, "AvpSchema<DataT> requires an aggregate of diameter fields");

    static constexpr std::size_t fieldCount = yautils::fieldsCount<DataT>();

    static constexpr auto fields  = details::makeFieldInfos<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto entries = details::makeEntries<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto table   = yautils::staticHash::makeMap<entries>();
};
}  // namespace fastdiam

#endif
