/*
 * Arena data structure
 *
 * Allocations advance through one preallocated block. Individual allocations
 * are never resized or freed, release the arena to reclaim the block
 */

#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <limits>

#include "utility/macros.hpp"

namespace ds::arena
{

struct Arena
{
  ubyte* memory;
  u64 cap, used;
};

auto
init
(u64 cap) -> Arena
{
  assert(cap > 0);
  assert(cap <= std::numeric_limits<size_t>::max());

  ubyte* memory = (ubyte*)std::malloc((size_t)cap);
  assert(memory != nullptr);

  return {
    .memory = memory,
    .cap = cap,
    .used = 0
  };
}

auto
release
(Arena& arena) -> void
{
  std::free(arena.memory);
  arena = {};
}

// Allocate an aligned region without making another allocation.
auto
alloc
(Arena& arena, u64 size, u64 alignment) -> void*
{
  assert(arena.memory != nullptr);
  assert(size > 0);
  assert(alignment > 0 && (alignment & (alignment - 1)) == 0);
  assert(arena.used <= arena.cap);

  uintptr_t base = (uintptr_t)arena.memory;
  assert(base <= UINTPTR_MAX - arena.used);

  uintptr_t current = base + (uintptr_t)arena.used;
  u64 misalignment = (u64)(current & (uintptr_t)(alignment - 1));
  u64 padding = (alignment - misalignment) & (alignment - 1);
  assert(padding <= arena.cap - arena.used);

  u64 offset = arena.used + padding;
  assert(size <= arena.cap - offset);

  ubyte* result = arena.memory + offset;
  arena.used = offset + size;
  return result;
}

}
