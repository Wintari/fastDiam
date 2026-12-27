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
}  // namespace fastdiam

using TestMessageA = fastdiam::Message<fastdiam::TestMessageBodyA, 16777251U, 316U, fastdiam::MessageKind::Request>;
using TestMessageB = fastdiam::Message<fastdiam::TestMessageBodyB, 16777251U, 316U, fastdiam::MessageKind::Answer>;
using TestMessageError =
    fastdiam::Message<fastdiam::TestMessageBodyError, 16777251U, 316U, fastdiam::MessageKind::Error>;

static_assert(std::same_as<TestMessageA::DataType, fastdiam::TestMessageBodyA>);
static_assert(std::same_as<fastdiam::MessageInfo<TestMessageA>::DataType, fastdiam::TestMessageBodyA>);
static_assert(fastdiam::MessageInfo<TestMessageA>::applicationId == 16777251U);
static_assert(fastdiam::MessageInfo<TestMessageA>::commandCode == 316U);
static_assert(fastdiam::MessageInfo<TestMessageA>::kind == fastdiam::MessageKind::Request);
static_assert(fastdiam::MessageInfo<TestMessageA>::isRequest);
static_assert(not fastdiam::MessageInfo<TestMessageA>::isError);
static_assert(fastdiam::MessageInfo<TestMessageError>::isError);
static_assert(std::has_virtual_destructor_v<fastdiam::BaseMessage>);
static_assert(std::derived_from<TestMessageA, fastdiam::BaseMessage>);
static_assert(std::derived_from<TestMessageA, fastdiam::TestMessageBodyA>);

int main()
{
    auto message = fastdiam::makeMessage<TestMessageA>(0x11223344U, 0x55667788U, true, false);
    if (not message)
    {
        return 1;
    }
    if (not message->arena or message->version() != 1U or message->applicationId() != 16777251U or
        message->commandCode() != 316U or message->commandFlags() != 0xC0U or message->hopByHopId() != 0x11223344U or
        message->endToEndId() != 0x55667788U)
    {
        return 2;
    }

    auto* typed = message->as<TestMessageA>();
    if (typed == nullptr or typed != message.get() or message->as<TestMessageB>() != nullptr or
        message->as<TestMessageError>() != nullptr)
    {
        return 3;
    }

    typed->value = 42;
    if (message->value != 42)
    {
        return 4;
    }

    fastdiam::BaseMessage*       base      = message.get();
    const fastdiam::BaseMessage& constBase = *base;
    if (base->as<TestMessageA>() != typed or constBase.as<TestMessageA>() != typed)
    {
        return 5;
    }

    auto answer = fastdiam::makeMessage<TestMessageB>(0U, 1U);
    if (not answer or answer->commandFlags() != 0U or answer->as<TestMessageB>() == nullptr or
        answer->as<TestMessageA>() != nullptr)
    {
        return 6;
    }

    auto errorAnswer = fastdiam::makeMessage<TestMessageError>(0U, 1U);
    if (not errorAnswer or errorAnswer->commandFlags() != 0x20U or errorAnswer->as<TestMessageError>() == nullptr or
        errorAnswer->as<TestMessageB>() != nullptr)
    {
        return 7;
    }

    auto retransmitted = fastdiam::makeMessage<TestMessageA>(0U, 1U, false, true);
    if (not retransmitted or retransmitted->commandFlags() != 0x90U)
    {
        return 8;
    }

    if (fastdiam::makeMessage<TestMessageB>(0U, 1U, false, true))
    {
        return 9;
    }

    return 0;
}
