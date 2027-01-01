// NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access): the test builds fixed-size wire bytes itself.
#include <fastdiam/codec/decode.hpp>
#include <gtest/gtest.h>

#include <yautils/allocators/arena.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <span>

namespace
{
// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables): test-only state used by the replaced operator new.
bool        alignedNothrowFailureArmed           = false;
std::size_t alignedNothrowSuccessesBeforeFailure = 0;
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables)

void armAlignedNothrowFailure(std::size_t successesBeforeFailure) noexcept
{
    alignedNothrowFailureArmed           = true;
    alignedNothrowSuccessesBeforeFailure = successesBeforeFailure;
}

struct OomLeafData
{
    fastdiam::Required<fastdiam::Avp<61, 0, fastdiam::Unsigned32, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>>
        value;
};

using OomLeafAvp = fastdiam::Avp<60, 0, OomLeafData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

// The oversized alignment forces a dedicated heap allocation on the first group create.
struct alignas(yautils::allocators::defaultArenaBlockSize) OomGroupData
{
    fastdiam::Required<OomLeafAvp> leaf;
};

using OomGroupAvp = fastdiam::Avp<59, 0, OomGroupData, fastdiam::AvpFlag::None, fastdiam::AvpFlag::None>;

struct RequiredOomData
{
    fastdiam::Required<OomGroupAvp> group;
};

using RequiredOomMessage = fastdiam::Message<RequiredOomData,
                                             fastdiam::ApplicationId<16777251U>,
                                             fastdiam::CommandCode<320U>,
                                             fastdiam::MessageType::Request>;

struct OptionalOomData
{
    fastdiam::Optional<OomGroupAvp> group;
};

using OptionalOomMessage = fastdiam::Message<OptionalOomData,
                                             fastdiam::ApplicationId<16777251U>,
                                             fastdiam::CommandCode<321U>,
                                             fastdiam::MessageType::Request>;

class OneBlockSource
{
public:
    [[nodiscard]] static std::size_t blockSize() noexcept { return blockBytes; }
    [[nodiscard]] static std::size_t blockAlignment() noexcept { return 16U; }

    [[nodiscard]] void* allocateBlock() noexcept
    {
        if (taken)
        {
            return nullptr;
        }
        taken = true;
        return storage.data();
    }

    static void releaseBlock(void*) noexcept {}

private:
    // 16-byte Arena block header + Arena (88) + message (64) + group data (16); the leaf needs more.
    static constexpr std::size_t blockBytes = 184U;
    alignas(16U) std::array<std::byte, blockBytes> storage {};
    bool taken = false;
};

void store24(std::span<std::byte> bytes, std::uint32_t value) noexcept
{
    bytes[0] = static_cast<std::byte>((value >> 16U) & 0xFFU);
    bytes[1] = static_cast<std::byte>((value >> 8U) & 0xFFU);
    bytes[2] = static_cast<std::byte>(value & 0xFFU);
}

void store32(std::span<std::byte> bytes, std::uint32_t value) noexcept
{
    bytes[0] = static_cast<std::byte>((value >> 24U) & 0xFFU);
    bytes[1] = static_cast<std::byte>((value >> 16U) & 0xFFU);
    bytes[2] = static_cast<std::byte>((value >> 8U) & 0xFFU);
    bytes[3] = static_cast<std::byte>(value & 0xFFU);
}

std::array<std::byte, 20> makeHeaderOnlyMessage()
{
    std::array<std::byte, 20> wire {};
    wire[0] = std::byte {1};
    store24(std::span(wire).subspan(1, 3), 20U);
    wire[4] = std::byte {0x80U};
    store24(std::span(wire).subspan(5, 3), 320U);
    store32(std::span(wire).subspan(8, 4), 16777251U);
    return wire;
}
}  // namespace

// NOLINTBEGIN(readability-inconsistent-declaration-parameter-name): libc++ declares operator new with implementation-reserved names.
// Test-only replacement: fail one aligned nothrow allocation to exercise arena fallback failure.
void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    if (alignedNothrowFailureArmed)
    {
        if (alignedNothrowSuccessesBeforeFailure != 0)
        {
            --alignedNothrowSuccessesBeforeFailure;
        }
        else
        {
            alignedNothrowFailureArmed = false;
            return nullptr;
        }
    }
    return ::operator new(size, alignment);
}
// NOLINTEND(readability-inconsistent-declaration-parameter-name)

TEST(MaterializationOomTests, All)
{
    armAlignedNothrowFailure(1);
    auto requiredOom = RequiredOomMessage::create(1U, 2U);
    if (requiredOom or alignedNothrowFailureArmed)
    {
        FAIL() << "legacy exit code " << 1;
    }

    auto optionalOom = OptionalOomMessage::create(3U, 4U);
    if (not optionalOom or optionalOom->group.exists())
    {
        FAIL() << "legacy exit code " << 2;
    }
    armAlignedNothrowFailure(0);
    auto* first = optionalOom->group.operator->();
    if (first != nullptr or optionalOom->group.exists() or alignedNothrowFailureArmed)
    {
        FAIL() << "legacy exit code " << 3;
    }
    auto* retry = optionalOom->group.operator->();
    if (retry == nullptr or not optionalOom->group.exists())
    {
        FAIL() << "legacy exit code " << 4;
    }

    auto           wire = makeHeaderOnlyMessage();
    OneBlockSource controlSource;
    auto           control = fastdiam::decodeMessage<RequiredOomMessage>(wire, controlSource);
    if (not control.second or control.second->as<fastdiam::MissingRequiredAvpError>() == nullptr)
    {
        FAIL() << "legacy exit code " << 5;
    }

    OneBlockSource failingSource;
    armAlignedNothrowFailure(0);
    auto failed = fastdiam::decodeMessage<RequiredOomMessage>(wire, failingSource);
    if (not failed.second or failed.second->as<fastdiam::OutOfMemoryError>() == nullptr or alignedNothrowFailureArmed)
    {
        FAIL() << "legacy exit code " << 6;
    }
}

// NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
