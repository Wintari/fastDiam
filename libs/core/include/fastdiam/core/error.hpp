#ifndef FASTDIAM_CORE_ERROR_HPP
#define FASTDIAM_CORE_ERROR_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <utility>

#include <yautils/allocators/arena.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/header.hpp>

namespace fastdiam
{
enum class ErrorCode : std::uint8_t
{
    UnsupportedVersion,
    InvalidMessageLength,
    InvalidHeaderFlags,
    UnknownMessageType,
    InvalidAvpLength,
    InvalidAvpFlags,
    InvalidAvpValue,
    MissingRequiredAvp,
    UnknownMandatoryAvp,
    AvpNotAllowed,
    AvpOccursTooManyTimes,
    AvpOccursTooFewTimes,
    InvalidGroupedAvp,
    OutOfMemory,
};

struct AvpKey
{
    std::uint32_t code   = 0;
    std::uint32_t vendor = 0;
};

struct AvpContext
{
    AvpKey        key;
    std::uint8_t  flags          = 0;
    std::uint32_t declaredLength = 0;
    std::uint32_t offset         = 0;
    std::uint32_t availableBytes = 0;
};

class Error : public DiamHeader, public yautils::intrusive::RefCounted<Error>
{
public:
    Error(const Error&)            = delete;
    Error& operator=(const Error&) = delete;
    Error(Error&&)                 = delete;
    Error& operator=(Error&&)      = delete;

    ErrorCode                                           errorCode {};
    yautils::intrusive::Ptr<yautils::allocators::Arena> arena;
    std::size_t                                         offset = 0;

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCodeValue; }
    [[nodiscard]] ExactErrorT* as() noexcept
    {
        if (errorCode != ExactErrorT::errorCodeValue)
        {
            return nullptr;
        }
        return static_cast<ExactErrorT*>(this);
    }

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCodeValue; }
    [[nodiscard]] const ExactErrorT* as() const noexcept
    {
        if (errorCode != ExactErrorT::errorCodeValue)
        {
            return nullptr;
        }
        return static_cast<const ExactErrorT*>(this);
    }

    virtual ~Error() noexcept = default;

protected:
    Error(ErrorCode                                           codeValue,
          const DiamHeader&                                   headerValue,
          yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue,
          std::size_t                                         offsetValue) noexcept
        : DiamHeader(headerValue)
        , errorCode(codeValue)
        , arena(std::move(arenaValue))
        , offset(offsetValue)
    {
    }
};

using DecodeError = yautils::intrusive::Ptr<Error>;

class UnsupportedVersionError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnsupportedVersion;

    explicit UnsupportedVersionError(const DiamHeader& headerValue) noexcept : Error(errorCodeValue, headerValue, {}, 0)
    {
    }
};

class InvalidMessageLengthError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidMessageLength;

    std::uint32_t declaredLength = 0;
    std::size_t   actualLength   = 0;

    InvalidMessageLengthError(const DiamHeader& headerValue,
                              std::uint32_t     declaredLengthValue,
                              std::size_t       actualLengthValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , declaredLength(declaredLengthValue)
        , actualLength(actualLengthValue)
    {
    }
};

class InvalidHeaderFlagsError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidHeaderFlags;

    explicit InvalidHeaderFlagsError(const DiamHeader& headerValue) noexcept : Error(errorCodeValue, headerValue, {}, 0)
    {
    }
};

class UnknownMessageTypeError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnknownMessageType;

    explicit UnknownMessageTypeError(const DiamHeader& headerValue) noexcept : Error(errorCodeValue, headerValue, {}, 0)
    {
    }
};

class InvalidAvpLengthError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpLength;

    AvpContext avp;

    InvalidAvpLengthError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class InvalidAvpFlagsError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpFlags;

    AvpContext avp;

    InvalidAvpFlagsError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class InvalidAvpValueError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpValue;

    AvpContext avp;

    InvalidAvpValueError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class MissingRequiredAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::MissingRequiredAvp;

    AvpKey missing;

    MissingRequiredAvpError(const DiamHeader& headerValue, const AvpKey& missingValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , missing(missingValue)
    {
    }
};

class UnknownMandatoryAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnknownMandatoryAvp;

    AvpContext avp;

    UnknownMandatoryAvpError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class AvpNotAllowedError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpNotAllowed;

    AvpContext avp;

    AvpNotAllowedError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class AvpOccursTooManyTimesError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooManyTimes;

    AvpContext  avp;
    std::size_t maximum = 0;

    AvpOccursTooManyTimesError(const DiamHeader& headerValue,
                               const AvpContext& avpValue,
                               std::size_t       maximumValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
        , maximum(maximumValue)
    {
    }
};

class AvpOccursTooFewTimesError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooFewTimes;

    AvpKey      key;
    std::size_t minimum = 0;
    std::size_t actual  = 0;

    AvpOccursTooFewTimesError(const DiamHeader& headerValue,
                              const AvpKey&     keyValue,
                              std::size_t       minimumValue,
                              std::size_t       actualValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , key(keyValue)
        , minimum(minimumValue)
        , actual(actualValue)
    {
    }
};

class InvalidGroupedAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidGroupedAvp;

    AvpContext avp;

    InvalidGroupedAvpError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avp(avpValue)
    {
    }
};

class OutOfMemoryError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::OutOfMemory;

    std::size_t requestedBytes = 0;

    OutOfMemoryError(const DiamHeader& headerValue, std::size_t requestedBytesValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , requestedBytes(requestedBytesValue)
    {
    }
};

namespace details
{
template <class ErrorT, class... ArgumentsT>
[[nodiscard]] DecodeError makeDecodeError(ArgumentsT&&... arguments)
{
    auto error = yautils::intrusive::make<ErrorT>(std::forward<ArgumentsT>(arguments)...);
    if (not error)
    {
        std::terminate();
    }
    return DecodeError(std::move(error));
}
}  // namespace details
}  // namespace fastdiam

#endif
