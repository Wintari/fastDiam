#include <fastdiam/codec/error.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>

static_assert(
    not std::is_constructible_v<fastdiam::UnsupportedVersionError, const fastdiam::DiamHeader&, fastdiam::ArenaPtr>);
static_assert(not std::is_constructible_v<fastdiam::InvalidMessageLengthError,
                                          const fastdiam::DiamHeader&,
                                          std::uint32_t,
                                          std::size_t,
                                          fastdiam::ArenaPtr>);
static_assert(not std::is_constructible_v<fastdiam::InvalidAvpValueError,
                                          const fastdiam::DiamHeader&,
                                          const fastdiam::AvpContext&,
                                          fastdiam::ArenaPtr>);
static_assert(
    not std::
        is_constructible_v<fastdiam::OutOfMemoryError, const fastdiam::DiamHeader&, std::size_t, fastdiam::ArenaPtr>);

TEST(ErrorTests, StaticFactoriesCreateTypedErrors)
{
    auto arena = yautils::allocators::Arena::create();
    ASSERT_TRUE(arena);

    const fastdiam::DiamHeader header {fastdiam::diameterVersion,
                                       std::uint8_t {0x80U},
                                       316U,
                                       16777251U,
                                       0x11223344U,
                                       0x55667788U};

    auto error = fastdiam::UnsupportedVersionError::create(header, fastdiam::ArenaPtr(arena.get()));
    ASSERT_TRUE(error);

    auto defaultArenaError = fastdiam::UnsupportedVersionError::create(header);
    ASSERT_TRUE(defaultArenaError);
    EXPECT_EQ(error->getErrorCode(), fastdiam::ErrorCode::UnsupportedVersion);
    EXPECT_NE(error->as<fastdiam::UnsupportedVersionError>(), nullptr);
    EXPECT_EQ(error->getOffset(), 0U);

    auto outOfMemory = fastdiam::OutOfMemoryError::create(header, 123U, fastdiam::ArenaPtr(arena.get()));
    ASSERT_TRUE(outOfMemory);
    auto* outOfMemoryError = outOfMemory->as<fastdiam::OutOfMemoryError>();
    ASSERT_NE(outOfMemoryError, nullptr);
    EXPECT_EQ(outOfMemoryError->getRequestedBytes(), 123U);

    auto tooMany = fastdiam::AvpOccursTooManyTimesError::create(header,
                                                                fastdiam::AvpContext {
                                                                    fastdiam::AvpKey {42U, 10415U},
                                                                    0x40U,
                                                                    16U,
                                                                    20U,
                                                                    8U
    },
                                                                3U,
                                                                fastdiam::ArenaPtr(arena.get()));
    ASSERT_TRUE(tooMany);
    auto* tooManyError = tooMany->as<fastdiam::AvpOccursTooManyTimesError>();
    ASSERT_NE(tooManyError, nullptr);
    EXPECT_EQ(tooManyError->getMaximum(), 3U);
    EXPECT_EQ(tooManyError->getAvp().getKey().getCode(), 42U);
    EXPECT_EQ(tooManyError->getOffset(), 20U);
}
