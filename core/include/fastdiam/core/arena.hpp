#ifndef FASTDIAM_CORE_ARENA_HPP
#define FASTDIAM_CORE_ARENA_HPP

#include <yautils/allocators/arena.hpp>

namespace fastdiam
{
using ArenaPtr = yautils::intrusive::Ptr<yautils::allocators::Arena>;
}  // namespace fastdiam

#endif
