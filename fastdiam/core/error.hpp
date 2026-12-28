#ifndef FASTDIAM_CORE_ERROR_HPP
#define FASTDIAM_CORE_ERROR_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <new>
#include <utility>

#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/header.hpp>
#include <yautils/allocators/arena.hpp>

namespace fastdiam
{

using ArenaPtr = yautils::intrusive::Ptr<yautils::allocators::Arena>;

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

class AvpKey
{
public:
    constexpr AvpKey() noexcept = default;
    constexpr AvpKey(std::uint32_t codeValue, std::uint32_t vendorValue) noexcept
        : codeValue(codeValue)
        , vendorValue(vendorValue)
    {
    }

    [[nodiscard]] constexpr std::uint32_t code() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::uint32_t vendor() const noexcept { return vendorValue; }

private:
    std::uint32_t codeValue   = 0;
    std::uint32_t vendorValue = 0;
};

class AvpContext
{
public:
    constexpr AvpContext() noexcept = default;
    constexpr AvpContext(AvpKey        keyValue,
                         std::uint8_t  flagsValue,
                         std::uint32_t declaredLengthValue,
                         std::uint32_t offsetValue,
                         std::uint32_t availableBytesValue) noexcept
        : keyValue(keyValue)
        , declaredLengthValue(declaredLengthValue)
        , offsetValue(offsetValue)
        , availableBytesValue(availableBytesValue)
        , flagsValue(flagsValue)
    {
    }

    [[nodiscard]] constexpr const AvpKey& key() const noexcept { return keyValue; }
    [[nodiscard]] constexpr std::uint8_t  flags() const noexcept { return flagsValue; }
    [[nodiscard]] constexpr std::uint32_t declaredLength() const noexcept { return declaredLengthValue; }
    [[nodiscard]] constexpr std::uint32_t offset() const noexcept { return offsetValue; }
    // Bytes available for this AVP from its start: the declared full AVP length for a parsed AVP,
    // or the remaining buffer bytes when the AVP length itself is invalid.
    [[nodiscard]] constexpr std::uint32_t availableBytes() const noexcept { return availableBytesValue; }

private:
    AvpKey        keyValue;
    std::uint32_t declaredLengthValue = 0;
    std::uint32_t offsetValue         = 0;
    std::uint32_t availableBytesValue = 0;
    std::uint8_t  flagsValue          = 0;
};

class Error;

using ErrorPtr = yautils::intrusive::Ptr<Error>;

class ErrorDeleter
{
public:
    explicit ErrorDeleter(ArenaPtr arenaValue) noexcept : arena(std::move(arenaValue)) {}

    void operator()(Error* error) noexcept;

private:
    ArenaPtr arena;
};

class Error : public DiamHeader, public yautils::intrusive::RefCounted<Error, ErrorDeleter>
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
    Error(ErrorCode codeValue, const DiamHeader& headerValue, ArenaPtr arenaValue, std::size_t offsetValue) noexcept
        : DiamHeader(headerValue)
        , yautils::intrusive::RefCounted<Error, ErrorDeleter>(ErrorDeleter {std::move(arenaValue)})
        , offsetValue(offsetValue)
        , codeValue(codeValue)
    {
    }

    template <class ErrorT, class... ArgumentsT>
    [[nodiscard, gnu::noinline]] static ErrorPtr createInArena(ArenaPtr arenaValue, ArgumentsT&&... arguments) noexcept
    {
        if (not arenaValue)
        {
            arenaValue = yautils::allocators::Arena::create();
            if (not arenaValue)
            {
                std::terminate();
            }
        }
        auto* storage = arenaValue->allocate(sizeof(ErrorT), alignof(ErrorT));
        if (storage == nullptr)
        {
            std::terminate();
        }
        auto* error =
            ::new(static_cast<void*>(storage)) ErrorT(std::forward<ArgumentsT>(arguments)..., std::move(arenaValue));
        return ErrorPtr(error);
    }

private:
    std::size_t offsetValue = 0;
    ErrorCode   codeValue {};
};

inline void ErrorDeleter::operator()(Error* error) noexcept
{
    error->~Error();
}

class UnsupportedVersionError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue, ArenaPtr arenaValue = {}) noexcept
    {
        return Error::createInArena<UnsupportedVersionError>(std::move(arenaValue), headerValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnsupportedVersion;

private:
    explicit UnsupportedVersionError(const DiamHeader& headerValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
    {
    }
};

class InvalidMessageLengthError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         std::uint32_t     declaredLengthValue,
                                         std::size_t       actualLengthValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidMessageLengthError>(std::move(arenaValue),
                                                               headerValue,
                                                               declaredLengthValue,
                                                               actualLengthValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidMessageLength;

    [[nodiscard]] std::uint32_t declaredLength() const noexcept { return declaredLengthValue; }
    [[nodiscard]] std::size_t   actualLength() const noexcept { return actualLengthValue; }

private:
    std::size_t   actualLengthValue   = 0;
    std::uint32_t declaredLengthValue = 0;

    InvalidMessageLengthError(const DiamHeader& headerValue,
                              std::uint32_t     declaredLengthValue,
                              std::size_t       actualLengthValue,
                              ArenaPtr          arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
        , actualLengthValue(actualLengthValue)
        , declaredLengthValue(declaredLengthValue)
    {
    }
};

class InvalidHeaderFlagsError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue, ArenaPtr arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidHeaderFlagsError>(std::move(arenaValue), headerValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidHeaderFlags;

private:
    explicit InvalidHeaderFlagsError(const DiamHeader& headerValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
    {
    }
};

class UnknownMessageTypeError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue, ArenaPtr arenaValue = {}) noexcept
    {
        return Error::createInArena<UnknownMessageTypeError>(std::move(arenaValue), headerValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnknownMessageType;

private:
    explicit UnknownMessageTypeError(const DiamHeader& headerValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
    {
    }
};

class InvalidAvpLengthError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidAvpLengthError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpLength;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpLengthError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class InvalidAvpFlagsError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidAvpFlagsError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpFlags;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpFlagsError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class InvalidAvpValueError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidAvpValueError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidAvpValue;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpValueError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class MissingRequiredAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpKey&     missingValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<MissingRequiredAvpError>(std::move(arenaValue), headerValue, missingValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::MissingRequiredAvp;

    [[nodiscard]] const AvpKey& missing() const noexcept { return missingValue; }

private:
    AvpKey missingValue;

    MissingRequiredAvpError(const DiamHeader& headerValue, const AvpKey& missingValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
        , missingValue(missingValue)
    {
    }
};

class UnknownMandatoryAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<UnknownMandatoryAvpError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::UnknownMandatoryAvp;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    UnknownMandatoryAvpError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class AvpNotAllowedError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<AvpNotAllowedError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpNotAllowed;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    AvpNotAllowedError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class AvpOccursTooManyTimesError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         std::size_t       maximumValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<AvpOccursTooManyTimesError>(std::move(arenaValue),
                                                                headerValue,
                                                                avpValue,
                                                                maximumValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooManyTimes;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    std::size_t maximumValue = 0;
    AvpContext  avpValue;

public:
    [[nodiscard]] std::size_t maximum() const noexcept { return maximumValue; }

private:
    AvpOccursTooManyTimesError(const DiamHeader& headerValue,
                               const AvpContext& avpValue,
                               std::size_t       maximumValue,
                               ArenaPtr          arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , maximumValue(maximumValue)
        , avpValue(avpValue)
    {
    }
};

class AvpOccursTooFewTimesError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpKey&     keyValue,
                                         std::size_t       minimumValue,
                                         std::size_t       actualValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<AvpOccursTooFewTimesError>(std::move(arenaValue),
                                                               headerValue,
                                                               keyValue,
                                                               minimumValue,
                                                               actualValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::AvpOccursTooFewTimes;

    [[nodiscard]] const AvpKey& key() const noexcept { return keyValue; }
    [[nodiscard]] std::size_t   minimum() const noexcept { return minimumValue; }
    [[nodiscard]] std::size_t   actual() const noexcept { return actualValue; }

private:
    std::size_t minimumValue = 0;
    std::size_t actualValue  = 0;
    AvpKey      keyValue;

    AvpOccursTooFewTimesError(const DiamHeader& headerValue,
                              const AvpKey&     keyValue,
                              std::size_t       minimumValue,
                              std::size_t       actualValue,
                              ArenaPtr          arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
        , minimumValue(minimumValue)
        , actualValue(actualValue)
        , keyValue(keyValue)
    {
    }
};

class InvalidGroupedAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         const AvpContext& avpValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<InvalidGroupedAvpError>(std::move(arenaValue), headerValue, avpValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::InvalidGroupedAvp;

    [[nodiscard]] const AvpContext& avp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidGroupedAvpError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.offset())
        , avpValue(avpValue)
    {
    }
};

class OutOfMemoryError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& headerValue,
                                         std::size_t       requestedBytesValue,
                                         ArenaPtr          arenaValue = {}) noexcept
    {
        return Error::createInArena<OutOfMemoryError>(std::move(arenaValue), headerValue, requestedBytesValue);
    }
    static constexpr ErrorCode errorCodeValue = ErrorCode::OutOfMemory;

    [[nodiscard]] std::size_t requestedBytes() const noexcept { return requestedBytesValue; }

private:
    std::size_t requestedBytesValue = 0;

    OutOfMemoryError(const DiamHeader& headerValue, std::size_t requestedBytesValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), 0)
        , requestedBytesValue(requestedBytesValue)
    {
    }
};
}  // namespace fastdiam

#endif
