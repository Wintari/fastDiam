#ifndef FASTDIAM_CORE_ERROR_ERRORTYPES_HPP
#define FASTDIAM_CORE_ERROR_ERRORTYPES_HPP

#include <cstddef>
#include <cstdint>
#include <utility>

#include <fastdiam/core/error/baseError.hpp>

namespace fastdiam
{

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

    [[nodiscard]] std::uint32_t getDeclaredLength() const noexcept { return declaredLengthValue; }
    [[nodiscard]] std::size_t   getActualLength() const noexcept { return actualLengthValue; }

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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpLengthError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpFlagsError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidAvpValueError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpKey& getMissing() const noexcept { return missingValue; }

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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    UnknownMandatoryAvpError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    AvpNotAllowedError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    std::size_t maximumValue = 0;
    AvpContext  avpValue;

public:
    [[nodiscard]] std::size_t getMaximum() const noexcept { return maximumValue; }

private:
    AvpOccursTooManyTimesError(const DiamHeader& headerValue,
                               const AvpContext& avpValue,
                               std::size_t       maximumValue,
                               ArenaPtr          arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] const AvpKey& getKey() const noexcept { return keyValue; }
    [[nodiscard]] std::size_t   getMinimum() const noexcept { return minimumValue; }
    [[nodiscard]] std::size_t   getActual() const noexcept { return actualValue; }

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

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avpValue; }

private:
    AvpContext avpValue;

    InvalidGroupedAvpError(const DiamHeader& headerValue, const AvpContext& avpValue, ArenaPtr arenaValue) noexcept
        : Error(errorCodeValue, headerValue, std::move(arenaValue), avpValue.getOffset())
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

    [[nodiscard]] std::size_t getRequestedBytes() const noexcept { return requestedBytesValue; }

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
