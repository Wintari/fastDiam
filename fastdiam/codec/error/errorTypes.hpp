#ifndef FASTDIAM_CORE_ERROR_ERRORTYPES_HPP
#define FASTDIAM_CORE_ERROR_ERRORTYPES_HPP

#include <cstddef>
#include <cstdint>
#include <utility>

#include <fastdiam/codec/error/baseError.hpp>

namespace fastdiam
{

class UnsupportedVersionError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<UnsupportedVersionError>(std::move(arena), header);
    }
    static constexpr ErrorCode errorCode = ErrorCode::UnsupportedVersion;

private:
    explicit UnsupportedVersionError(const DiamHeader& header, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
    {
    }
};

class InvalidMessageLengthError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header,
                                         std::uint32_t     declaredLength,
                                         std::size_t       actualLength,
                                         ArenaPtr          arena = {}) noexcept
    {
        return Error::createInArena<InvalidMessageLengthError>(std::move(arena), header, declaredLength, actualLength);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidMessageLength;

    [[nodiscard]] std::uint32_t getDeclaredLength() const noexcept { return declaredLength; }
    [[nodiscard]] std::size_t   getActualLength() const noexcept { return actualLength; }

private:
    std::size_t   actualLength   = 0;
    std::uint32_t declaredLength = 0;

    InvalidMessageLengthError(const DiamHeader& header,
                              std::uint32_t     declaredLength,
                              std::size_t       actualLength,
                              ArenaPtr          arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
        , actualLength(actualLength)
        , declaredLength(declaredLength)
    {
    }
};

class InvalidHeaderFlagsError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<InvalidHeaderFlagsError>(std::move(arena), header);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidHeaderFlags;

private:
    explicit InvalidHeaderFlagsError(const DiamHeader& header, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
    {
    }
};

class UnknownMessageTypeError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<UnknownMessageTypeError>(std::move(arena), header);
    }
    static constexpr ErrorCode errorCode = ErrorCode::UnknownMessageType;

private:
    explicit UnknownMessageTypeError(const DiamHeader& header, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
    {
    }
};

class InvalidAvpLengthError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<InvalidAvpLengthError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidAvpLength;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    InvalidAvpLengthError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class InvalidAvpFlagsError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<InvalidAvpFlagsError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidAvpFlags;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    InvalidAvpFlagsError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class InvalidAvpValueError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<InvalidAvpValueError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidAvpValue;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    InvalidAvpValueError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class MissingRequiredAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpKey& missing, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<MissingRequiredAvpError>(std::move(arena), header, missing);
    }
    static constexpr ErrorCode errorCode = ErrorCode::MissingRequiredAvp;

    [[nodiscard]] const AvpKey& getMissing() const noexcept { return missing; }

private:
    AvpKey missing;

    MissingRequiredAvpError(const DiamHeader& header, const AvpKey& missing, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
        , missing(missing)
    {
    }
};

class UnknownMandatoryAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<UnknownMandatoryAvpError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::UnknownMandatoryAvp;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    UnknownMandatoryAvpError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class AvpNotAllowedError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<AvpNotAllowedError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::AvpNotAllowed;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    AvpNotAllowedError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class AvpOccursTooManyTimesError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header,
                                         const AvpContext& avp,
                                         std::size_t       maximum,
                                         ArenaPtr          arena = {}) noexcept
    {
        return Error::createInArena<AvpOccursTooManyTimesError>(std::move(arena), header, avp, maximum);
    }
    static constexpr ErrorCode errorCode = ErrorCode::AvpOccursTooManyTimes;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    std::size_t maximum = 0;
    AvpContext  avp;

public:
    [[nodiscard]] std::size_t getMaximum() const noexcept { return maximum; }

private:
    AvpOccursTooManyTimesError(const DiamHeader& header,
                               const AvpContext& avp,
                               std::size_t       maximum,
                               ArenaPtr          arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , maximum(maximum)
        , avp(avp)
    {
    }
};

class AvpOccursTooFewTimesError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header,
                                         const AvpKey&     key,
                                         std::size_t       minimum,
                                         std::size_t       actual,
                                         ArenaPtr          arena = {}) noexcept
    {
        return Error::createInArena<AvpOccursTooFewTimesError>(std::move(arena), header, key, minimum, actual);
    }
    static constexpr ErrorCode errorCode = ErrorCode::AvpOccursTooFewTimes;

    [[nodiscard]] const AvpKey& getKey() const noexcept { return key; }
    [[nodiscard]] std::size_t   getMinimum() const noexcept { return minimum; }
    [[nodiscard]] std::size_t   getActual() const noexcept { return actual; }

private:
    std::size_t minimum = 0;
    std::size_t actual  = 0;
    AvpKey      key;

    AvpOccursTooFewTimesError(const DiamHeader& header,
                              const AvpKey&     key,
                              std::size_t       minimum,
                              std::size_t       actual,
                              ArenaPtr          arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
        , minimum(minimum)
        , actual(actual)
        , key(key)
    {
    }
};

class InvalidGroupedAvpError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena = {}) noexcept
    {
        return Error::createInArena<InvalidGroupedAvpError>(std::move(arena), header, avp);
    }
    static constexpr ErrorCode errorCode = ErrorCode::InvalidGroupedAvp;

    [[nodiscard]] const AvpContext& getAvp() const noexcept { return avp; }

private:
    AvpContext avp;

    InvalidGroupedAvpError(const DiamHeader& header, const AvpContext& avp, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), avp.getOffset())
        , avp(avp)
    {
    }
};

class OutOfMemoryError final : public Error
{
public:
    friend class Error;

    [[nodiscard]] static ErrorPtr create(const DiamHeader& header,
                                         std::size_t       requestedBytes,
                                         ArenaPtr          arena = {}) noexcept
    {
        return Error::createInArena<OutOfMemoryError>(std::move(arena), header, requestedBytes);
    }
    static constexpr ErrorCode errorCode = ErrorCode::OutOfMemory;

    [[nodiscard]] std::size_t getRequestedBytes() const noexcept { return requestedBytes; }

private:
    std::size_t requestedBytes = 0;

    OutOfMemoryError(const DiamHeader& header, std::size_t requestedBytes, ArenaPtr arena) noexcept
        : Error(errorCode, header, std::move(arena), 0)
        , requestedBytes(requestedBytes)
    {
    }
};

}  // namespace fastdiam

#endif
