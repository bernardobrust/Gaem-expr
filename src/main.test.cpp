#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <type_traits>

#include "utility/concepts.hpp"
#include "utility/macros.hpp"
#include "utility/basic_math.cpp"
#include "ds/arena.cpp"
#include "ds/dyn_arr.cpp"
#include "tests/astf.hpp"
#include "tests/dyn_arr_test.cpp"
#include "tests/arena_test.cpp"

auto
main
() -> s32
{
  // We'll or the rs latter
  s32 r = test_dyn_arr();
  r |= test_arena();

  return r;
}
