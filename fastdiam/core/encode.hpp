#ifndef FASTDIAM_CORE_ENCODE_HPP
#define FASTDIAM_CORE_ENCODE_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <numeric>
#include <span>
#include <type_traits>

#include <fastdiam/core/avp.hpp>
#include <fastdiam/core/bitMask.hpp>
#include <fastdiam/core/decoder/avpFrameMeta.hpp>
#include <fastdiam/core/decoder/avpSchema.hpp>
#include <fastdiam/core/error.hpp>
#include <fastdiam/core/message.hpp>
#include <fastdiam/core/wireTypes.hpp>

namespace fastdiam
{
namespace details
{
template <class ValueT>
struct AvpValueEncoder;

template <>
struct AvpValueEncoder<Unsigned32>
{
    [[nodiscard]] static std::size_t encodedSize(const Unsigned32&) noexcept { return 4; }
    static void                      encode(Unsigned32 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint32_t>(out, value);
    }
};

template <>
struct AvpValueEncoder<Unsigned64>
{
    [[nodiscard]] static std::size_t encodedSize(const Unsigned64&) noexcept { return 8; }
    static void                      encode(Unsigned64 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint64_t>(out, value);
    }
};

template <class EnumT>
struct AvpValueEncoder<BitMask<EnumT>>
{
    using Underlying = typename BitMask<EnumT>::Underlying;

    [[nodiscard]] static std::size_t encodedSize(const BitMask<EnumT>&) noexcept { return sizeof(Underlying); }
    static void                      encode(BitMask<EnumT> value, std::span<std::byte> out) noexcept
    {
        if constexpr (sizeof(Underlying) == 4)
        {
            details::storeBigEndian<std::uint32_t>(out, value.value());
        }
        else
        {
            details::storeBigEndian<std::uint64_t>(out, value.value());
        }
    }
};

template <>
struct AvpValueEncoder<Integer32>
{
    [[nodiscard]] static std::size_t encodedSize(const Integer32&) noexcept { return 4; }
    static void                      encode(Integer32 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint32_t>(out, std::bit_cast<std::uint32_t>(value));
    }
};

template <>
struct AvpValueEncoder<Integer64>
{
    [[nodiscard]] static std::size_t encodedSize(const Integer64&) noexcept { return 8; }
    static void                      encode(Integer64 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint64_t>(out, std::bit_cast<std::uint64_t>(value));
    }
};

template <>
struct AvpValueEncoder<Float32>
{
    [[nodiscard]] static std::size_t encodedSize(const Float32&) noexcept { return 4; }
    static void                      encode(Float32 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint32_t>(out, std::bit_cast<std::uint32_t>(value));
    }
};

template <>
struct AvpValueEncoder<Float64>
{
    [[nodiscard]] static std::size_t encodedSize(const Float64&) noexcept { return 8; }
    static void                      encode(Float64 value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint64_t>(out, std::bit_cast<std::uint64_t>(value));
    }
};

template <StringValue ValueT>
struct AvpValueEncoder<ValueT>
{
    [[nodiscard]] static std::size_t encodedSize(const ValueT& value) noexcept { return value.view().size(); }
    static void                      encode(const ValueT& value, std::span<std::byte> out) noexcept
    {
        const auto view = value.view();
        std::ranges::copy(std::as_bytes(std::span(view.data(), view.size())), out.begin());
    }
};

template <OctetStringValue ValueT>
struct AvpValueEncoder<ValueT>
{
    [[nodiscard]] static std::size_t encodedSize(const ValueT& value) noexcept { return value.view().size(); }
    static void                      encode(const ValueT& value, std::span<std::byte> out) noexcept
    {
        std::ranges::copy(value.view(), out.begin());
    }
};

template <>
struct AvpValueEncoder<Address>
{
    [[nodiscard]] static std::size_t encodedSize(const Address& value) noexcept { return 2U + value.getBytes().size(); }
    static void                      encode(const Address& value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint16_t>(out.first(2), static_cast<std::uint16_t>(value.getFamily()));
        std::ranges::copy(value.getBytes(), out.begin() + 2);
    }
};

template <>
struct AvpValueEncoder<Time>
{
    [[nodiscard]] static std::size_t encodedSize(const Time&) noexcept { return 4; }
    static void                      encode(const Time& value, std::span<std::byte> out) noexcept
    {
        details::storeBigEndian<std::uint32_t>(out, value.getSecondsSince1900());
    }
};

template <class ValueT>
requires std::is_enum_v<ValueT>
struct AvpValueEncoder<ValueT>
{
    using UnderlyingType = std::underlying_type_t<ValueT>;

    [[nodiscard]] static std::size_t encodedSize(const ValueT&) noexcept { return 4; }
    static void                      encode(ValueT value, std::span<std::byte> out) noexcept
    {
        const auto raw = static_cast<UnderlyingType>(value);
        if constexpr (std::is_signed_v<UnderlyingType>)
        {
            details::storeBigEndian<std::uint32_t>(out, std::bit_cast<std::uint32_t>(raw));
        }
        else
        {
            details::storeBigEndian<std::uint32_t>(out, raw);
        }
    }
};

template <class DataT>
[[nodiscard]] std::size_t encodedAvpFieldsSize(const DataT& data) noexcept;

template <class DataT>
std::size_t encodeAvpFields(const DataT& data, std::span<std::byte> out) noexcept;

template <class AvpT>
struct AvpWriter;

template <class AvpT>
requires(not GroupedValue<typename AvpT::ValueType>)
struct AvpWriter<AvpT>
{
    [[nodiscard]] static std::size_t contentSize(const AvpT& value) noexcept
    {
        return AvpValueEncoder<typename AvpT::ValueType>::encodedSize(value.get());
    }

    static void writeContent(const AvpT& value, std::span<std::byte> out) noexcept
    {
        AvpValueEncoder<typename AvpT::ValueType>::encode(value.get(), out);
    }
};

template <class AvpT>
requires GroupedValue<typename AvpT::ValueType>
struct AvpWriter<AvpT>
{
    [[nodiscard]] static std::size_t contentSize(const AvpT& value) noexcept
    {
        const auto* data = value.operator->();
        assert(data != nullptr);
        if (data == nullptr) [[unlikely]]
        {
            return 0;
        }
        return encodedAvpFieldsSize(*data);
    }

    [[nodiscard]] static std::size_t writeContent(const AvpT& value, std::span<std::byte> out) noexcept
    {
        const auto* data = value.operator->();
        assert(data != nullptr);
        if (data != nullptr) [[likely]]
        {
            return encodeAvpFields(*data, out);
        }
        return 0U;
    }
};

template <class AvpT>
[[nodiscard]] constexpr std::size_t avpHeaderSize() noexcept
{
    return 8U + (AvpT::vendor != 0 ? 4U : 0U);
}

template <class AvpT>
[[nodiscard]] std::size_t encodedAvpSize(const AvpT& avp) noexcept
{
    const auto contentSize = AvpWriter<AvpT>::contentSize(avp);
    return avpPaddedLength(avpHeaderSize<AvpT>() + contentSize);
}

template <class AvpT>
std::size_t encodeOneAvp(const AvpT& avp, std::span<std::byte> out, std::uint8_t fieldFlags) noexcept
{
    constexpr auto headerSize = avpHeaderSize<AvpT>();
    assert(out.size() >= headerSize);

    details::storeBigEndian<std::uint32_t>(out.first(4), AvpT::code);
    const auto flags =
        static_cast<std::uint8_t>(fieldFlags | (AvpT::vendor != 0 ? static_cast<std::uint8_t>(AvpFlag::Vendor) : 0U));
    out.subspan(4, 1).front() = static_cast<std::byte>(flags);
    if constexpr (AvpT::vendor != 0)
    {
        details::storeBigEndian<std::uint32_t>(out.subspan(8, 4), AvpT::vendor);
    }

    // Grouped content is written first and its length backpatched: encode() has already
    // validated the whole output capacity via encodedSize(), so grouped size need not
    // be recomputed here. Scalar values keep their exact-size slice.
    std::size_t contentSize = 0;
    if constexpr (GroupedValue<typename AvpT::ValueType>)
    {
        contentSize = AvpWriter<AvpT>::writeContent(avp, out.subspan(headerSize));
    }
    else
    {
        contentSize = AvpWriter<AvpT>::contentSize(avp);
        AvpWriter<AvpT>::writeContent(avp, out.subspan(headerSize, contentSize));
    }
    const auto avpLength = headerSize + contentSize;
    const auto padded    = avpPaddedLength(avpLength);
    assert(out.size() >= padded);
    details::storeBigEndian<std::uint32_t>(out.subspan(5, 3), static_cast<std::uint32_t>(avpLength));
    if (avpLength != padded)
    {
        std::fill(out.begin() + avpLength, out.begin() + padded, std::byte {0});
    }
    return padded;
}

[[nodiscard]] inline std::size_t encodedAvpSize(const RawAvp& avp) noexcept
{
    const auto headerSize = 8U + (avp.vendorId != 0U ? 4U : 0U);
    return avpPaddedLength(headerSize + avp.value.size());
}

inline std::size_t encodeOneAvp(const RawAvp& avp, std::span<std::byte> out, std::uint8_t fieldFlags) noexcept
{
    const auto headerSize = 8U + (avp.vendorId != 0U ? 4U : 0U);
    const auto length     = headerSize + avp.value.size();
    const auto padded     = avpPaddedLength(length);
    assert(out.size() >= padded);
    details::storeBigEndian<std::uint32_t>(out.first(4), avp.avpCode);
    const auto flags = static_cast<std::uint8_t>(
        avp.flagsValue | fieldFlags | (avp.vendorId != 0U ? static_cast<std::uint8_t>(AvpFlag::Vendor) : 0U));
    out[4] = static_cast<std::byte>(flags);
    details::storeBigEndian<std::uint32_t>(out.subspan(5, 3), static_cast<std::uint32_t>(length));
    if (avp.vendorId != 0U)
    {
        details::storeBigEndian<std::uint32_t>(out.subspan(8, 4), avp.vendorId);
    }
    std::ranges::copy(avp.value, out.begin() + headerSize);
    if (length != padded)
    {
        std::fill(out.begin() + length, out.begin() + padded, std::byte {0});
    }
    return padded;
}

template <class FieldT>
struct FieldEncoder;

template <class AvpT>
struct FieldEncoder<Required<AvpT>>
{
    [[nodiscard]] static std::size_t encodedSize(const Required<AvpT>& field) noexcept
    {
        return encodedAvpSize(static_cast<const AvpT&>(field));
    }

    static std::size_t encode(const Required<AvpT>& field, std::span<std::byte> out, std::uint8_t flags) noexcept
    {
        return encodeOneAvp(static_cast<const AvpT&>(field), out, flags);
    }
};

template <class AvpT>
struct FieldEncoder<Optional<AvpT>>
{
    [[nodiscard]] static std::size_t encodedSize(const Optional<AvpT>& field) noexcept
    {
        return field.exists() ? encodedAvpSize(static_cast<const AvpT&>(field)) : 0U;
    }

    static std::size_t encode(const Optional<AvpT>& field, std::span<std::byte> out, std::uint8_t flags) noexcept
    {
        return field.exists() ? encodeOneAvp(static_cast<const AvpT&>(field), out, flags) : 0U;
    }
};

template <class AvpT, std::size_t minValue, std::size_t maxValue>
struct FieldEncoder<Repeated<AvpT, minValue, maxValue>>
{
    [[nodiscard]] static std::size_t encodedSize(const Repeated<AvpT, minValue, maxValue>& field) noexcept
    {
        return std::accumulate(field.begin(),
                               field.end(),
                               std::size_t {0},
                               [](std::size_t total, const auto& item) { return total + encodedAvpSize(item); });
    }

    static std::size_t encode(const Repeated<AvpT, minValue, maxValue>& field,
                              std::span<std::byte>                      out,
                              std::uint8_t                              flags) noexcept
    {
        std::size_t offset = 0;
        for (const auto& item : field)
        {
            offset += encodeOneAvp(item, out.subspan(offset), flags);
        }
        return offset;
    }
};

template <class DataT, std::size_t... indices>
[[nodiscard]] std::size_t encodedAvpFieldsSizeImpl(const DataT& data, std::index_sequence<indices...>) noexcept
{
    return (std::size_t {0} + ... +
            FieldEncoder<yautils::FieldType<indices, DataT>>::encodedSize(yautils::getField<indices>(data)));
}

template <class DataT>
[[nodiscard]] std::size_t encodedAvpFieldsSize(const DataT& data) noexcept
{
    return encodedAvpFieldsSizeImpl(data, std::make_index_sequence<yautils::fieldsCount<DataT>()> {});
}

// Keep this fold out of line: GCC otherwise inlines it into the encoded-size fold (0x21a -> 0xa89 body).
template <class DataT, std::size_t... indices>
[[gnu::noinline]] std::size_t encodeAvpFieldsImpl(const DataT&         data,
                                                  std::span<std::byte> out,
                                                  std::index_sequence<indices...>) noexcept
{
    std::size_t offset = 0;
    ((offset +=
      FieldEncoder<yautils::FieldType<indices, DataT>>::encode(yautils::getField<indices>(data),
                                                               out.subspan(offset),
                                                               std::get<indices>(AvpSchema<DataT>::fields).flags)),
     ...);
    return offset;
}

template <class DataT>
std::size_t encodeAvpFields(const DataT& data, std::span<std::byte> out) noexcept
{
    return encodeAvpFieldsImpl(data, out, std::make_index_sequence<yautils::fieldsCount<DataT>()> {});
}
}  // namespace details

template <class MessageT>
requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; }
[[nodiscard]] inline std::size_t encodedSize(const MessageT& message) noexcept
{
    using DataT = MessageInfo<MessageT>::DataType;
    return diamHeaderSize + details::encodedAvpFieldsSize(static_cast<const DataT&>(message));
}

template <class MessageT>
requires std::derived_from<MessageT, BaseMessage> and requires { MessageInfo<MessageT>::applicationId; }
[[nodiscard]] inline std::size_t encode(const MessageT& message, std::span<std::byte> output) noexcept
{
    using DataT      = MessageInfo<MessageT>::DataType;
    const auto total = encodedSize(message);
    assert(output.size() >= total);
    if (output.size() < total or total > 0xFFFFFFU) [[unlikely]]
    {
        std::terminate();
    }

    output.front() = static_cast<std::byte>(message.getVersion());
    details::storeBigEndian<std::uint32_t>(output.subspan(1, 3), 0U);
    output.subspan(4, 1).front() = static_cast<std::byte>(message.getCommandFlags());
    details::storeBigEndian<std::uint32_t>(output.subspan(5, 3), message.getCommandCode());
    details::storeBigEndian<std::uint32_t>(output.subspan(8, 4), message.getApplicationId());
    details::storeBigEndian<std::uint32_t>(output.subspan(12, 4), message.getHopByHopId());
    details::storeBigEndian<std::uint32_t>(output.subspan(16, 4), message.getEndToEndId());

    const auto written = details::encodeAvpFields(static_cast<const DataT&>(message), output.subspan(diamHeaderSize));
    const auto length  = static_cast<std::uint32_t>(diamHeaderSize + written);
    assert(length == total);
    details::storeBigEndian<std::uint32_t>(output.subspan(1, 3), length);
    return length;
}
}  // namespace fastdiam

#endif
