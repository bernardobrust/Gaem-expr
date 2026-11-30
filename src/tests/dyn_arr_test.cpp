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
