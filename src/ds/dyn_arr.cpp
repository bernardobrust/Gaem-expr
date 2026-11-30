/*
 * Standard Dynamic Array data structure
 *
 * Optional parameters like growth and shrink have default values
 */

namespace ds::dyn_arr
{

template<SimpleType T>
struct DynArr
{
  s64 cap, len;
  T* data;

  // We'll overload this for simplicity, also, it's obvious
  auto
  operator[]
  (s64 index) -> T&
  {
    assert(index >= 0 && index < len);
    return data[index];
  }
};

// Helpers
// Shrink to power of 2 garants good cache alignment in the common case
template<SimpleType T>
local
auto
dyn_arr_shrink_to_power_of_2
(DynArr<T>& xs) -> void
{
  assert(xs.len >= 0);
  assert(xs.cap >= xs.len);

  s64 new_cap = xs.len == 0 ? 0 : next_power_of_2(xs.len);

  if (new_cap == xs.cap)
    return;

  if (new_cap == 0) {
    ::free(xs.data);
    xs.data = nullptr;
    xs.cap = 0;
    return;
  }

  T* data = (T*)realloc(xs.data, sizeof(T) * new_cap);
  assert(data != nullptr);

  xs.data = data;
  xs.cap = new_cap;
}

// Actions

template<SimpleType T>
auto
init
(s64 initial_cap) -> DynArr<T>
{
  assert(initial_cap >= 1);

  T* data = (T*)malloc(sizeof(T) * initial_cap);
  assert(data != nullptr);

  return {
    .cap = initial_cap,
    .len = 0,
    .data = data
  };
}

template<SimpleType T>
auto
free
(DynArr<T>& xs) -> void
{
  assert(xs.data != nullptr);
  ::free(xs.data);
  xs = {};
}

template<SimpleType T>
auto
push
(DynArr<T>& xs, const T& elem, f32 growth_factor = 2.0f) -> void
{
  assert(xs.data != nullptr);
  assert(growth_factor > 1.0f);

  // Preserve elem in case it aliases an existing array element
  T value = elem;

  // Resize if necessary
  if (xs.len >= xs.cap) {
    s64 new_cap = (s64)ceil(xs.cap * growth_factor);
    assert(new_cap > xs.cap);

    T* data = (T*)realloc(xs.data, sizeof(T) * new_cap);

    assert(data != nullptr);

    xs.data = data;
    xs.cap = new_cap;
  }

  xs.data[xs.len++] = value;
}

template<SimpleType T>
auto
insert
(DynArr<T>& xs, const T& elem, s64 where, f32 growth_factor = 2.0f) -> void
{
  assert(xs.data != nullptr);
  assert(where >= 0 && where <= xs.len);
  assert(growth_factor > 1.0f);

  // Preserve elem in case it aliases an existing array element
  T value = elem;

  // Resize if necessary
  if (xs.len >= xs.cap) {
    s64 new_cap = (s64)ceil(xs.cap * growth_factor);
    assert(new_cap > xs.cap);

    T* data = (T*)realloc(xs.data, sizeof(T) * new_cap);

    assert(data != nullptr);

    xs.data = data;
    xs.cap = new_cap;
  }

  // Open space for the new element
  memmove(xs.data + where + 1, xs.data + where, sizeof(T) * (xs.len - where));

  xs.data[where] = value;
  ++xs.len;
}

template<SimpleType T>
auto
pop
(DynArr<T>& xs, bool shrink = false) -> void
{
  assert(xs.data != nullptr);
  assert(xs.len > 0);

  --xs.len;

  if (shrink)
    dyn_arr_shrink_to_power_of_2(xs);
}

// In case the caller is using as a stack
template<SimpleType T>
auto
pop_with_return
(DynArr<T>& xs, bool shrink = false) -> T
{
  assert(xs.data != nullptr);
  assert(xs.len > 0);

  T value = xs.data[--xs.len];

  if (shrink)
    dyn_arr_shrink_to_power_of_2(xs);

  return value;
}

// Out-of-order removal
template<SimpleType T>
auto
remove
(DynArr<T>& xs, s64 where) -> void
{
  assert(xs.data != nullptr);
  assert(where >= 0 && where < xs.len);

  xs.data[where] = xs.data[--xs.len];
}

}
