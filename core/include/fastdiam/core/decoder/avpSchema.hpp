#ifndef FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP
#define FASTDIAM_CORE_DECODER_AVPSCHEMA_HPP

#include <algorithm>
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
// NOLINTBEGIN(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
template <std::size_t bitCount>
struct FieldMask
{
    static constexpr std::size_t         wordCount = (bitCount + 63U) / 64U;
    std::array<std::uint64_t, wordCount> words {};

    [[nodiscard]] constexpr bool test(std::size_t index) const noexcept
    {
        return (words[index / 64U] & (std::uint64_t {1} << (index % 64U))) != 0;
    }

    constexpr void set(std::size_t index) noexcept { words[index / 64U] |= std::uint64_t {1} << (index % 64U); }

    [[nodiscard]] constexpr bool any() const noexcept
    {
        return std::ranges::any_of(words, [](std::uint64_t word) { return word != 0; });
    }

    [[nodiscard]] constexpr FieldMask operator&(const FieldMask& other) const noexcept
    {
        FieldMask result;
        for (std::size_t index = 0; index < wordCount; ++index)
        {
            result.words[index] = words[index] & other.words[index];
        }
        return result;
    }

    [[nodiscard]] constexpr FieldMask operator~() const noexcept
    {
        FieldMask result;
        for (std::size_t index = 0; index < wordCount; ++index)
        {
            result.words[index] = ~words[index];
        }
        return result;
    }
};
// NOLINTEND(cppcoreguidelines-pro-bounds-constant-array-index, cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

enum class FieldShape : std::uint8_t
{
    Required,
    Optional,
    Repeated,
};

template <class FieldT>
struct FieldTraits;

template <class AvpT>
struct FieldTraits<Required<AvpT>>
{
    using AvpType                         = AvpT;
    using ValueType                       = AvpT::ValueType;
    static constexpr FieldShape  shape    = FieldShape::Required;
    static constexpr std::size_t minCount = 1;
    static constexpr std::size_t maxCount = 1;
};

template <class AvpT>
struct FieldTraits<Optional<AvpT>>
{
    using AvpType                         = AvpT;
    using ValueType                       = AvpT::ValueType;
    static constexpr FieldShape  shape    = FieldShape::Optional;
    static constexpr std::size_t minCount = 0;
    static constexpr std::size_t maxCount = 1;
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
struct FieldTraits<Repeated<AvpT, minValue, maxValue>>
{
    using AvpType                         = AvpT;
    using ValueType                       = AvpT::ValueType;
    static constexpr FieldShape  shape    = FieldShape::Repeated;
    static constexpr std::size_t minCount = minValue;
    static constexpr std::size_t maxCount = maxValue;
};

struct AvpFieldInfo
{
    std::size_t   index {};
    std::uint64_t key {};
    FieldShape    shape {};
    std::size_t   minCount {};
    std::size_t   maxCount {};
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
    using Traits  = FieldTraits<FieldT>;
    using AvpType = Traits::AvpType;
    return AvpFieldInfo {
        index,
        avpKey(AvpType::code, AvpType::vendor),
        Traits::shape,
        Traits::minCount,
        Traits::maxCount,
    };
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

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeRequiredMask(std::index_sequence<indices...>) noexcept
{
    FieldMask<sizeof...(indices)> mask {};
    ((FieldTraits<yautils::FieldType<indices, DataT>>::minCount != 0 ? mask.set(indices) : void()), ...);
    return mask;
}

template <class DataT, std::size_t... indices>
[[nodiscard]] consteval auto makeSingleMask(std::index_sequence<indices...>) noexcept
{
    FieldMask<sizeof...(indices)> mask {};
    // cppcheck-suppress knownConditionTrueFalse
    ((FieldTraits<yautils::FieldType<indices, DataT>>::maxCount == 1 ? mask.set(indices) : void()), ...);
    return mask;
}
}  // namespace details

template <class DataT>
struct AvpSchema
{
    static_assert(GroupedValue<DataT>, "AvpSchema<DataT> requires an aggregate of diameter fields");

    static constexpr std::size_t fieldCount = yautils::fieldsCount<DataT>();
    using Mask                              = details::FieldMask<fieldCount>;

    static constexpr auto fields       = details::makeFieldInfos<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto entries      = details::makeEntries<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr auto table        = yautils::staticHash::makeMap<entries>();
    static constexpr Mask requiredMask = details::makeRequiredMask<DataT>(std::make_index_sequence<fieldCount> {});
    static constexpr Mask singleMask   = details::makeSingleMask<DataT>(std::make_index_sequence<fieldCount> {});
};
}  // namespace fastdiam

#endif
