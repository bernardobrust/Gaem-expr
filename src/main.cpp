#include <print>
#include <type_traits>
#include <cassert>
#include <cmath>

#include "utility/concepts.hpp"
#include "utility/macros.hpp"
#include "utility/basic_math.cpp"
#include "ds/dyn_arr.cpp"

auto
main
() -> s32
{
  ds::dyn_arr::DynArr<s32> xs = ds::dyn_arr::init<s32>(1);

  ds::dyn_arr::push(xs, 10);
  ds::dyn_arr::push(xs, 40);
  ds::dyn_arr::push(xs, 20);
  ds::dyn_arr::push(xs, 123);
  ds::dyn_arr::pop(xs);
  ds::dyn_arr::insert(xs, 321, 0);
  ds::dyn_arr::remove(xs, 1);

  for (s32 i{0}; i < xs.len; ++i)
    std::print("xs[i] = {}\n", xs[i]);

  return 0;
}
