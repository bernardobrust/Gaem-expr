constexpr
auto
next_power_of_2
(s64 x) -> s64
{
  if (x <= 1)
    return 1;

  --x;
  x |= x >> 1;
  x |= x >> 2;
  x |= x >> 4;
  x |= x >> 8;
  x |= x >> 16;
  x |= x >> 32;

  return x + 1;
}
