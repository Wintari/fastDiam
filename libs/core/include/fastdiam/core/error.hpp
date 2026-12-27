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

    [[nodiscard]] constexpr ErrorCode   errorCode() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::size_t offset() const noexcept { return offsetValue; }

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCodeValue; }
    [[nodiscard]] ExactErrorT* as() noexcept
    {
        if (codeValue != ExactErrorT::errorCodeValue)
        {
            return nullptr;
        }
        return static_cast<ExactErrorT*>(this);
    }

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCodeValue; }
    [[nodiscard]] const ExactErrorT* as() const noexcept
    {
        if (codeValue != ExactErrorT::errorCodeValue)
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
        , codeValue(codeValue)
        , arenaValue(std::move(arenaValue))
        , offsetValue(offsetValue)
    {
    }

private:
    ErrorCode                                           codeValue {};
    yautils::intrusive::Ptr<yautils::allocators::Arena> arenaValue;
    std::size_t                                         offsetValue = 0;
};

using ErrorPtr = yautils::intrusive::Ptr<Error>;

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

    [[nodiscard]] std::uint32_t declaredLength() const noexcept { return declaredLengthValue; }
    [[nodiscard]] std::size_t   actualLength() const noexcept { return actualLengthValue; }

private:
    std::uint32_t declaredLengthValue = 0;
    std::size_t   actualLengthValue   = 0;

public:
    InvalidMessageLengthError(const DiamHeader& headerValue,
                              std::uint32_t     declaredLengthValue,
                              std::size_t       actualLengthValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , declaredLengthValue(declaredLengthValue)
        , actualLengthValue(actualLengthValue)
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

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    InvalidAvpLengthError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class InvalidAvpFlagsError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpFlags;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    InvalidAvpFlagsError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class InvalidAvpValueError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpValue;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    InvalidAvpValueError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class MissingRequiredAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::MissingRequiredAvp;

    [[nodiscard]] const AvpKey& missing() const noexcept { return missingValue; }

private:
    AvpKey missingValue;

public:
    MissingRequiredAvpError(const DiamHeader& headerValue, const AvpKey& missingValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , missingValue(missingValue)
    {
    }
};

class UnknownMandatoryAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnknownMandatoryAvp;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    UnknownMandatoryAvpError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class AvpNotAllowedError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpNotAllowed;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    AvpNotAllowedError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class AvpOccursTooManyTimesError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooManyTimes;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    [[nodiscard]] std::size_t maximum() const noexcept { return maximumValue; }

private:
    std::size_t maximumValue = 0;

public:
    AvpOccursTooManyTimesError(const DiamHeader& headerValue,
                               const AvpContext& avpValue,
                               std::size_t       maximumValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
        , maximumValue(maximumValue)
    {
    }
};

class AvpOccursTooFewTimesError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooFewTimes;

    [[nodiscard]] const AvpKey& key() const noexcept { return keyValue; }
    [[nodiscard]] std::size_t   minimum() const noexcept { return minimumValue; }
    [[nodiscard]] std::size_t   actual() const noexcept { return actualValue; }

private:
    AvpKey      keyValue;
    std::size_t minimumValue = 0;
    std::size_t actualValue  = 0;

public:
    AvpOccursTooFewTimesError(const DiamHeader& headerValue,
                              const AvpKey&     keyValue,
                              std::size_t       minimumValue,
                              std::size_t       actualValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , keyValue(keyValue)
        , minimumValue(minimumValue)
        , actualValue(actualValue)
    {
    }
};

class InvalidGroupedAvpError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidGroupedAvp;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

public:
    InvalidGroupedAvpError(const DiamHeader& headerValue, const AvpContext& avpValue) noexcept
        : Error(errorCodeValue, headerValue, {}, avpValue.offset)
        , avpValue(avpValue)
    {
    }
};

class OutOfMemoryError final : public Error
{
public:
    static constexpr ErrorCode errorCodeValue = ErrorCode::OutOfMemory;

    [[nodiscard]] std::size_t requestedBytes() const noexcept { return requestedBytesValue; }

private:
    std::size_t requestedBytesValue = 0;

public:
    OutOfMemoryError(const DiamHeader& headerValue, std::size_t requestedBytesValue) noexcept
        : Error(errorCodeValue, headerValue, {}, 0)
        , requestedBytesValue(requestedBytesValue)
    {
    }
};

namespace details
{
template <class ErrorT, class... ArgumentsT>
[[nodiscard]] ErrorPtr makeDecodeError(ArgumentsT&&... arguments)
{
    auto error = yautils::intrusive::make<ErrorT>(std::forward<ArgumentsT>(arguments)...);
    if (not error)
    {
        std::terminate();
    }
    return ErrorPtr(std::move(error));
}
}  // namespace details
}  // namespace fastdiam

#endif
