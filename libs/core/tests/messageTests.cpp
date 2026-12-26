#include <fastdiam/core/message.hpp>

#include <cstdint>
#include <type_traits>

namespace fastdiam
{
struct TestMessageBodyA
{
    std::uint32_t value = 0;
};

struct TestMessageBodyB
{
    std::uint32_t value = 0;
};

struct TestMessageBodyError
{
    std::uint32_t value = 0;
};

template <>
struct MessageTraits<TestMessageBodyA>
{
    static constexpr MessageKey messageKey {
        .applicationId = 16777251U,
        .commandCode   = 316U,
        .isRequest     = true,
        .isError       = false,
    };
};

template <>
struct MessageTraits<TestMessageBodyB>
{
    static constexpr MessageKey messageKey {
        .applicationId = 16777251U,
        .commandCode   = 316U,
        .isRequest     = false,
        .isError       = false,
    };
};

template <>
struct MessageTraits<TestMessageBodyError>
{
    static constexpr MessageKey messageKey {
        .applicationId = 16777251U,
        .commandCode   = 316U,
        .isRequest     = false,
        .isError       = true,
    };
};
}  // namespace fastdiam

static_assert(fastdiam::MessageBody<fastdiam::TestMessageBodyA>);
static_assert(not fastdiam::MessageBody<int>);
static_assert(std::has_virtual_destructor_v<fastdiam::BaseMessage>);
static_assert(std::derived_from<fastdiam::Message<fastdiam::TestMessageBodyA>, fastdiam::BaseMessage>);
static_assert(std::derived_from<fastdiam::Message<fastdiam::TestMessageBodyA>, fastdiam::TestMessageBodyA>);

namespace
{
fastdiam::DiamHeader makeHeader(std::uint8_t flags)
{
    fastdiam::DiamHeader header {};
    header.version       = 1U;
    header.messageLength = 20U;
    header.commandFlags  = flags;
    header.commandCode   = 316U;
    header.applicationId = 16777251U;
    return header;
}
}  // namespace

int main()
{
    auto message = fastdiam::makeMessage<fastdiam::TestMessageBodyA>(makeHeader(0x80U));
    if (not message)
    {
        return 1;
    }
    if (not message->arena or message->applicationId != 16777251U or message->commandCode != 316U)
    {
        return 2;
    }

    auto* body = message->as<fastdiam::TestMessageBodyA>();
    if (body == nullptr or message->as<fastdiam::TestMessageBodyB>() != nullptr or
        message->as<fastdiam::TestMessageBodyError>() != nullptr)
    {
        return 3;
    }

    body->value = 42;
    if (message->value != 42)
    {
        return 4;
    }

    fastdiam::BaseMessage*       base      = message.get();
    const fastdiam::BaseMessage& constBase = *base;
    if (base->as<fastdiam::TestMessageBodyA>() != body or constBase.as<fastdiam::TestMessageBodyA>() != body)
    {
        return 5;
    }

    auto answer = fastdiam::makeMessage<fastdiam::TestMessageBodyB>(makeHeader(0x00U));
    if (not answer or answer->as<fastdiam::TestMessageBodyB>() == nullptr or
        answer->as<fastdiam::TestMessageBodyA>() != nullptr)
    {
        return 6;
    }

    auto errorAnswer = fastdiam::makeMessage<fastdiam::TestMessageBodyError>(makeHeader(0x20U));
    if (not errorAnswer or errorAnswer->as<fastdiam::TestMessageBodyError>() == nullptr or
        errorAnswer->as<fastdiam::TestMessageBodyB>() != nullptr)
    {
        return 7;
    }

    return 0;
}
