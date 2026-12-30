#ifndef FASTDIAM_CORE_DECODER_AVPVALUEDECODER_HPP
#define FASTDIAM_CORE_DECODER_AVPVALUEDECODER_HPP

#include <bit>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/bitMask.hpp>
#include <fastdiam/core/decoder/avpFrameMeta.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
[[nodiscard, gnu::noinline]] ErrorPtr invalidAvpValue(const DiamHeader&           header,
                                                      const AvpFrameMeta&         avp,
                                                      yautils::allocators::Arena* arena) noexcept
{
    return InvalidAvpValueError::create(header, avpContextFromView(avp), ArenaPtr(arena));
}

template <class ValueT>
struct AvpValueDecoder;

template <>
struct AvpValueDecoder<Unsigned32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Unsigned32&                 out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = loadBigEndian<std::uint32_t>(avp.value());
        return {};
    }
};

template <>
struct AvpValueDecoder<Unsigned64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Unsigned64&                 out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = loadBigEndian<std::uint64_t>(avp.value());
        return {};
    }
};

template <class EnumT>
struct AvpValueDecoder<BitMask<EnumT>>
{
    using Underlying = typename BitMask<EnumT>::Underlying;

    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         BitMask<EnumT>&             out) noexcept
    {
        if (avp.value().size() != sizeof(Underlying)) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        if constexpr (sizeof(Underlying) == 4)
        {
            out.set(loadBigEndian<std::uint32_t>(avp.value()));
        }
        else
        {
            out.set(loadBigEndian<std::uint64_t>(avp.value()));
        }
        return {};
    }
};

template <>
struct AvpValueDecoder<Integer32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Integer32&                  out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Integer32>(loadBigEndian<std::uint32_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Integer64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Integer64&                  out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Integer64>(loadBigEndian<std::uint64_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Float32>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Float32&                    out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Float32>(loadBigEndian<std::uint32_t>(avp.value()));
        return {};
    }
};

template <>
struct AvpValueDecoder<Float64>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Float64&                    out) noexcept
    {
        if (avp.value().size() != 8) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = std::bit_cast<Float64>(loadBigEndian<std::uint64_t>(avp.value()));
        return {};
    }
};

template <StringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        const auto value = avp.value();
        if (value.empty())
        {
            out = ValueT {};
            return {};
        }
        out = ValueT {std::string_view(reinterpret_cast<const char*>(value.data()), value.size())};
        return {};
    }
};

template <OctetStringValue ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        out = ValueT {avp.value()};
        return {};
    }
};

template <>
struct AvpValueDecoder<Address>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Address&                    out) noexcept
    {
        if (avp.value().size() < 2) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        const auto familyValue = static_cast<std::uint16_t>(loadBigEndian<std::uint16_t>(avp.value().first(2)));
        if ((familyValue == 1 and avp.value().size() != 6) or (familyValue == 2 and avp.value().size() != 18))
            [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = Address {static_cast<AddressFamily>(familyValue), avp.value().subspan(2)};
        return {};
    }
};

template <>
struct AvpValueDecoder<Time>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         Time&                       out) noexcept
    {
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        out = Time {loadBigEndian<std::uint32_t>(avp.value())};
        return {};
    }
};

template <Enum32 ValueT>
struct AvpValueDecoder<ValueT>
{
    [[nodiscard]] static ErrorPtr decode(const DiamHeader&           header,
                                         const AvpFrameMeta&         avp,
                                         yautils::allocators::Arena* arena,
                                         ValueT&                     out) noexcept
    {
        using UnderlyingType = std::underlying_type_t<ValueT>;
        if (avp.value().size() != 4) [[unlikely]]
        {
            return invalidAvpValue(header, avp, arena);
        }
        if constexpr (std::is_signed_v<UnderlyingType>)
        {
            out = static_cast<ValueT>(std::bit_cast<std::int32_t>(loadBigEndian<std::uint32_t>(avp.value())));
        }
        else
        {
            out = static_cast<ValueT>(loadBigEndian<std::uint32_t>(avp.value()));
        }
        return {};
    }
};
}  // namespace details
}  // namespace fastdiam

#endif
