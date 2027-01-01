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

#include <fastdiam/codec/header.hpp>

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
    constexpr AvpKey(std::uint32_t code, std::uint32_t vendor) noexcept : code(code), vendor(vendor) {}

    [[nodiscard]] constexpr std::uint32_t getCode() const noexcept { return code; }
    [[nodiscard]] constexpr std::uint32_t getVendor() const noexcept { return vendor; }

private:
    std::uint32_t code   = 0;
    std::uint32_t vendor = 0;
};

class AvpContext
{
public:
    constexpr AvpContext() noexcept = default;
    constexpr AvpContext(AvpKey        key,
                         std::uint8_t  flags,
                         std::uint32_t declaredLength,
                         std::uint32_t offset,
                         std::uint32_t availableBytes) noexcept
        : key(key)
        , declaredLength(declaredLength)
        , offset(offset)
        , availableBytes(availableBytes)
        , flags(flags)
    {
    }

    [[nodiscard]] constexpr const AvpKey& getKey() const noexcept { return key; }
    [[nodiscard]] constexpr std::uint8_t  getFlags() const noexcept { return flags; }
    [[nodiscard]] constexpr std::uint32_t getDeclaredLength() const noexcept { return declaredLength; }
    [[nodiscard]] constexpr std::uint32_t getOffset() const noexcept { return offset; }
    // Bytes available for this AVP from its start: the declared full AVP length for a parsed AVP,
    // or the remaining buffer bytes when the AVP length itself is invalid.
    [[nodiscard]] constexpr std::uint32_t getAvailableBytes() const noexcept { return availableBytes; }

private:
    AvpKey        key;
    std::uint32_t declaredLength = 0;
    std::uint32_t offset         = 0;
    std::uint32_t availableBytes = 0;
    std::uint8_t  flags          = 0;
};

class Error;

using ErrorPtr = yautils::intrusive::Ptr<Error>;

class ErrorDeleter
{
public:
    explicit ErrorDeleter(ArenaPtr arena) noexcept : arena(std::move(arena)) {}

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

    [[nodiscard]] constexpr ErrorCode   getErrorCode() const noexcept { return code; }
    [[nodiscard]] constexpr std::size_t getOffset() const noexcept { return offset; }

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCode; }
    [[nodiscard]] ExactErrorT* as() noexcept
    {
        if (code != ExactErrorT::errorCode)
        {
            return nullptr;
        }
        return static_cast<ExactErrorT*>(this);
    }

    template <class ExactErrorT>
    requires std::derived_from<ExactErrorT, Error> and requires { ExactErrorT::errorCode; }
    [[nodiscard]] const ExactErrorT* as() const noexcept
    {
        if (code != ExactErrorT::errorCode)
        {
            return nullptr;
        }
        return static_cast<const ExactErrorT*>(this);
    }

    virtual ~Error() noexcept = default;

protected:
    Error(ErrorCode code, const DiamHeader& header, ArenaPtr arena, std::size_t offset) noexcept
        : DiamHeader(header)
        , yautils::intrusive::RefCounted<Error, ErrorDeleter>(ErrorDeleter {std::move(arena)})
        , offset(offset)
        , code(code)
    {
    }

    template <class ErrorT, class... ArgumentsT>
    [[nodiscard, gnu::noinline]] static ErrorPtr createInArena(ArenaPtr arena, ArgumentsT&&... arguments) noexcept
    {
        if (not arena)
        {
            arena = yautils::allocators::Arena::create();
            if (not arena)
            {
                std::terminate();
            }
        }
        auto* storage = arena->allocate(sizeof(ErrorT), alignof(ErrorT));
        if (storage == nullptr)
        {
            std::terminate();
        }
        auto* error =
            ::new(static_cast<void*>(storage)) ErrorT(std::forward<ArgumentsT>(arguments)..., std::move(arena));
        return ErrorPtr(error);
    }

private:
    std::size_t offset = 0;
    ErrorCode   code {};
};

inline void ErrorDeleter::operator()(Error* error) noexcept
{
    error->~Error();
}

}  // namespace fastdiam

#endif
