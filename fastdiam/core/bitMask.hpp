#ifndef FASTDIAM_CORE_BITMASK_HPP
#define FASTDIAM_CORE_BITMASK_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace fastdiam
{
template <class EnumT>
class BitMask
{
    static_assert(std::is_enum_v<EnumT>, "BitMask<EnumT> requires an enum type");
    static_assert(std::is_unsigned_v<std::underlying_type_t<EnumT>>,
                  "BitMask<EnumT> needs an unsigned underlying type");
    static_assert(sizeof(std::underlying_type_t<EnumT>) == 4 or sizeof(std::underlying_type_t<EnumT>) == 8,
                  "BitMask<EnumT> supports 32-bit and 64-bit masks");

public:
    using Underlying = std::underlying_type_t<EnumT>;

    constexpr BitMask() noexcept = default;
    explicit constexpr BitMask(Underlying value) noexcept : value_(value) {}

    [[nodiscard]] constexpr bool get(EnumT flag) const noexcept
    {
        return (value_ & static_cast<Underlying>(flag)) != 0;
    }

    constexpr void set(EnumT flag, bool enabled = true) noexcept
    {
        const auto bit = static_cast<Underlying>(flag);
        if (enabled)
        {
            value_ = value_ | bit;
        }
        else
        {
            value_ = value_ & static_cast<Underlying>(~bit);
        }
    }

    [[nodiscard]] constexpr Underlying value() const noexcept { return value_; }

    constexpr void set(Underlying value) noexcept { value_ = value; }

private:
    Underlying value_ = 0;
};
}  // namespace fastdiam

#endif
