auto
test_dyn_arr
() -> s32
{
  astf::start_testing();
  astf::start_group("dyn_arr");

  astf::start_test_suite("initialization and push");

  ds::dyn_arr::DynArr<s32> xs = ds::dyn_arr::init<s32>(1);

  astf_assert_equal(0, xs.len);
  astf_assert_equal(1, xs.cap);
  astf_assert_not_null(xs.data);

  ds::dyn_arr::push(xs, 10);
  ds::dyn_arr::push(xs, 40);
  ds::dyn_arr::push(xs, 20);

  astf_assert_equal(3, xs.len);
  astf_assert_true(xs.cap >= xs.len);
  astf_assert_equal(10, xs[0]);
  astf_assert_equal(40, xs[1]);
  astf_assert_equal(20, xs[2]);

  astf::retrieve_results();

  astf::start_test_suite("insert, remove, and aliased insert");

  ds::dyn_arr::insert(xs, 30, 1);

  astf_assert_equal(4, xs.len);
  astf_assert_equal(30, xs[1]);
  astf_assert_equal(40, xs[2]);

  ds::dyn_arr::insert(xs, xs[2], 0);

  astf_assert_equal(40, xs[0]);
  astf_assert_equal(5, xs.len);

  ds::dyn_arr::remove(xs, 2);

  astf_assert_equal(4, xs.len);
  astf_assert_equal(20, xs[2]);

  ds::dyn_arr::insert(xs, 77, xs.len);

  astf_assert_equal(5, xs.len);
  astf_assert_equal(77, xs[4]);

  ds::dyn_arr::remove(xs, xs.len - 1);

  astf_assert_equal(4, xs.len);
  astf_assert_equal(40, xs[3]);

  astf::retrieve_results();

  astf::start_test_suite("pop and shrink");

  ds::dyn_arr::push(xs, 99);
  s32 last = ds::dyn_arr::pop_with_return(xs);

  astf_assert_equal(99, last);
  astf_assert_equal(4, xs.len);

  ds::dyn_arr::pop(xs);

  astf_assert_equal(3, xs.len);

  ds::dyn_arr::pop(xs, true);

  astf_assert_equal(2, xs.len);
  astf_assert_equal(next_power_of_2(xs.len), xs.cap);
  astf_assert_true(xs.cap >= xs.len);

  astf::retrieve_results();

  astf::start_test_suite("push aliased across growth");

  ds::dyn_arr::DynArr<s32> alias_xs = ds::dyn_arr::init<s32>(1);
  ds::dyn_arr::push(alias_xs, 123);
  ds::dyn_arr::push(alias_xs, alias_xs[0]);

  astf_assert_equal(2, alias_xs.len);
  astf_assert_equal(123, alias_xs[0]);
  astf_assert_equal(123, alias_xs[1]);

  ds::dyn_arr::free(alias_xs);

  astf::retrieve_results();

  astf::start_test_suite("shrink helper branches");

  ds::dyn_arr::DynArr<s32> shrink_xs = ds::dyn_arr::init<s32>(4);
  ds::dyn_arr::push(shrink_xs, 1);
  ds::dyn_arr::push(shrink_xs, 2);
  ds::dyn_arr::push(shrink_xs, 3);
  ds::dyn_arr::push(shrink_xs, 4);

  ds::dyn_arr::pop(shrink_xs, true);

  astf_assert_equal(3, shrink_xs.len);
  astf_assert_equal(4, shrink_xs.cap);

  s32 popped = ds::dyn_arr::pop_with_return(shrink_xs, true);

  astf_assert_equal(3, popped);
  astf_assert_equal(2, shrink_xs.len);
  astf_assert_equal(2, shrink_xs.cap);

  ds::dyn_arr::pop(shrink_xs, true);

  astf_assert_equal(1, shrink_xs.len);
  astf_assert_equal(1, shrink_xs.cap);

  popped = ds::dyn_arr::pop_with_return(shrink_xs, true);

  astf_assert_equal(1, popped);
  astf_assert_equal(0, shrink_xs.len);
  astf_assert_equal(0, shrink_xs.cap);
  astf_assert_null(shrink_xs.data);

  astf::retrieve_results();

  astf::start_test_suite("free");

  ds::dyn_arr::free(xs);

  astf_assert_equal(0, xs.len);
  astf_assert_equal(0, xs.cap);
  astf_assert_null(xs.data);

  astf::retrieve_results();

  astf::end_group();
  astf::stop_testing();

  return astf::context.failed == 0 ? 0 : 1;
}
