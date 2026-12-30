#ifndef FASTDIAM_CORE_ERROR_BASEERROR_HPP
#define FASTDIAM_CORE_ERROR_BASEERROR_HPP

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <new>
#include <utility>

#include <yautils/allocators/arena.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <fastdiam/core/header.hpp>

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

    [[nodiscard]] constexpr std::uint32_t getCode() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::uint32_t getVendor() const noexcept { return vendorValue; }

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

    [[nodiscard]] constexpr const AvpKey& getKey() const noexcept { return keyValue; }
    [[nodiscard]] constexpr std::uint8_t  getFlags() const noexcept { return flagsValue; }
    [[nodiscard]] constexpr std::uint32_t getDeclaredLength() const noexcept { return declaredLengthValue; }
    [[nodiscard]] constexpr std::uint32_t getOffset() const noexcept { return offsetValue; }
    // Bytes available for this AVP from its start: the declared full AVP length for a parsed AVP,
    // or the remaining buffer bytes when the AVP length itself is invalid.
    [[nodiscard]] constexpr std::uint32_t getAvailableBytes() const noexcept { return availableBytesValue; }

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

    [[nodiscard]] constexpr ErrorCode   getErrorCode() const noexcept { return codeValue; }
    [[nodiscard]] constexpr std::size_t getOffset() const noexcept { return offsetValue; }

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

}  // namespace fastdiam

#endif
