#include <print>

#include "utility/macros.hpp"

auto
main
() -> s32
{
  s64 sza {GIGABYTE (4)};
  std::print ("Hello! 4gb is {} bytes\n", sza);

  return 0;
}
