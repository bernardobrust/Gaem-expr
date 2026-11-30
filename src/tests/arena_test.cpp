auto
test_arena
() -> s32
{
  astf::start_testing();
  astf::start_group("arena");

  astf::start_test_suite("initialize and aligned allocations");

  ds::arena::Arena arena = ds::arena::init(256);

  astf_assert_not_null(arena.memory);
  astf_assert_equal(256, arena.cap);
  astf_assert_equal(0, arena.used);

  void* first = ds::arena::alloc(arena, 3, 1);
  astf_assert_not_null(first);
  astf_assert_equal(3, arena.used);

  void* second = ds::arena::alloc(arena, 8, 8);
  astf_assert_not_null(second);
  astf_assert_equal(0, (uintptr_t)second % 8);
  astf_assert_true((uintptr_t)second > (uintptr_t)first);

  void* third = ds::arena::alloc(arena, 16, 16);
  astf_assert_not_null(third);
  astf_assert_equal(0, (uintptr_t)third % 16);
  astf_assert_true((uintptr_t)third > (uintptr_t)second);

  u64 remaining = arena.cap - arena.used;
  void* last = ds::arena::alloc(arena, remaining, 1);
  astf_assert_not_null(last);
  astf_assert_equal(arena.cap, arena.used);

  astf::retrieve_results();

  astf::start_test_suite("release and reset");

  ds::arena::release(arena);

  astf_assert_null(arena.memory);
  astf_assert_equal(0, arena.cap);
  astf_assert_equal(0, arena.used);

  astf::retrieve_results();

  astf::end_group();
  astf::stop_testing();

  return astf::context.failed == 0 ? 0 : 1;
}
