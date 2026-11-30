/*
 * A simple C++ testing framework (astf2)
 * Copyright (C) 2026  Bernardo Brust (the adm)
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * Port from the original C version performed by AI (Codex)
 */

#pragma once

#include <cmath>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <utility>

namespace astf
{

#ifndef ASTF_NO_ANSI_COLORS
constexpr const char* output_fail = "\x1b[31m";
constexpr const char* output_pass = "\x1b[32m";
constexpr const char* output_warn = "\x1b[33m";
constexpr const char* output_info = "\x1b[36m";
constexpr const char* output_normal = "\x1b[0m";
#else
constexpr const char* output_fail = "";
constexpr const char* output_pass = "";
constexpr const char* output_warn = "";
constexpr const char* output_info = "";
constexpr const char* output_normal = "";
#endif

struct Context
{
  unsigned passed = 0;
  unsigned failed = 0;
  unsigned fully_passed_suites = 0;
  unsigned fully_failed_suites = 0;
  unsigned fully_passed_groups = 0;
  unsigned fully_failed_groups = 0;
  unsigned partially_failed_suites = 0;
  unsigned partially_failed_groups = 0;
  const char* test_suite_name = "";
  const char* group_name = "";
  bool testing_active = false;
  bool group_active = false;
};

inline Context context{};

inline auto start_testing() -> void
{
  context.fully_passed_groups = 0;
  context.partially_failed_groups = 0;
  context.fully_failed_groups = 0;
  context.testing_active = true;
  std::printf("%s=== Starting Testing ===\n", output_info);
}

inline auto stop_testing() -> void
{
  if (!context.testing_active) return;
  std::printf("%s\n=== Testing Results ===\n", output_info);
  std::printf("%sGroups fully passed: %u\n", output_pass, context.fully_passed_groups);
  std::printf("%sGroups partially failed: %u\n", output_warn, context.partially_failed_groups);
  std::printf("%sGroups fully failed: %u\n%s", output_fail, context.fully_failed_groups, output_normal);
  context.testing_active = false;
}

inline auto start_group(const char* name) -> void
{
  context.group_name = name;
  context.fully_passed_suites = 0;
  context.partially_failed_suites = 0;
  context.fully_failed_suites = 0;
  context.group_active = true;
  std::printf("%s\n=== Starting Group: %s ===\n", output_info, name);
}

inline auto end_group() -> void
{
  if (!context.group_active) return;
  std::printf("%s\n=== Results for Group: %s ===\n", output_info, context.group_name);
  std::printf("%sSuites fully passed: %u\n", output_pass, context.fully_passed_suites);
  std::printf("%sSuites partially failed: %u\n", output_warn, context.partially_failed_suites);
  std::printf("%sSuites fully failed: %u\n%s", output_fail, context.fully_failed_suites, output_normal);
  if (context.testing_active) {
    if (context.partially_failed_suites > 0 || (context.fully_passed_suites > 0 && context.fully_failed_suites > 0))
      ++context.partially_failed_groups;
    else if (context.fully_failed_suites > 0)
      ++context.fully_failed_groups;
    else
      ++context.fully_passed_groups;
  }
  context.group_active = false;
}

inline auto start_test_suite(const char* name) -> void
{
  context.test_suite_name = name;
  context.passed = 0;
  context.failed = 0;
  std::printf("%s\n--- Starting Suite: %s ---\n", output_info, name);
}

inline auto retrieve_results() -> bool
{
  std::printf("%s--- Results for %s ---\n", output_info, context.test_suite_name);
  std::printf("%sPassed: %u\n", output_pass, context.passed);
  std::printf("%sFailed: %u\n%s", output_fail, context.failed, output_normal);
  if (context.group_active) {
    if (context.failed == 0) ++context.fully_passed_suites;
    else if (context.passed == 0) ++context.fully_failed_suites;
    else ++context.partially_failed_suites;
  }
  return context.failed == 0;
}

template<typename A, typename B>
inline auto assert_equal(const A& expected, const B& actual, const char* file, int line) -> void
{
  bool equal;
  if constexpr (std::is_convertible_v<A, const char*> && std::is_convertible_v<B, const char*>) {
    const char* lhs = expected;
    const char* rhs = actual;
    equal = lhs && rhs ? std::strcmp(lhs, rhs) == 0 : lhs == rhs;
  } else if constexpr (std::is_integral_v<A> && std::is_integral_v<B>) {
    equal = std::cmp_equal(expected, actual);
  } else {
    equal = expected == actual;
  }
  if (equal) ++context.passed;
  else {
    std::printf("%s[FAILED] %s:%d\n%sValues did not compare equal\n\n%s", output_fail, file, line, output_warn, output_normal);
    ++context.failed;
  }
}

template<typename T>
inline auto assert_true(T&& condition, const char* file, int line) -> void
{
  if (static_cast<bool>(condition)) ++context.passed;
  else { std::printf("%s[FAILED] %s:%d\n%sExpected true\n\n%s", output_fail, file, line, output_warn, output_normal); ++context.failed; }
}

template<typename T>
inline auto assert_false(T&& condition, const char* file, int line) -> void
{
  if (!static_cast<bool>(condition)) ++context.passed;
  else { std::printf("%s[FAILED] %s:%d\n%sExpected false\n\n%s", output_fail, file, line, output_warn, output_normal); ++context.failed; }
}

template<typename A, typename B, typename E>
inline auto assert_approx(A expected, B actual, E epsilon, const char* file, int line) -> void
{
  if (std::fabs(expected - actual) < epsilon) ++context.passed;
  else { std::printf("%s[FAILED] %s:%d\n%sExpected %.9g but got %.9g (epsilon %.9g)\n\n%s", output_fail, file, line, output_warn,
                     (double)expected, (double)actual, (double)epsilon, output_normal); ++context.failed; }
}

inline auto assert_not_null(const void* pointer, const char* file, int line) -> void
{
  if (pointer) ++context.passed;
  else { std::printf("%s[FAILED] %s:%d\n%sExpected a non-null pointer\n\n%s", output_fail, file, line, output_warn, output_normal); ++context.failed; }
}

template<typename T, typename L, typename H>
inline auto assert_range(T value, L minimum, H maximum, const char* file, int line) -> void
{
  if (value >= minimum && value <= maximum) ++context.passed;
  else { std::printf("%s[FAILED] %s:%d\n%sValue is outside the expected range\n\n%s", output_fail, file, line, output_warn, output_normal); ++context.failed; }
}

}

#define astf_assert_equal(expected, actual) ::astf::assert_equal((expected), (actual), __FILE__, __LINE__)
#define astf_assert_true(condition) ::astf::assert_true((condition), __FILE__, __LINE__)
#define astf_assert_false(condition) ::astf::assert_false((condition), __FILE__, __LINE__)
#define astf_assert_cond(expected, condition) ((expected) ? astf_assert_true(condition) : astf_assert_false(condition))
#define astf_assert_approx(expected, actual, epsilon) ::astf::assert_approx((expected), (actual), (epsilon), __FILE__, __LINE__)
#define astf_assert_null(pointer) astf_assert_equal(nullptr, (pointer))
#define astf_assert_not_null(pointer) ::astf::assert_not_null((pointer), __FILE__, __LINE__)
#define astf_assert_range(value, minimum, maximum) ::astf::assert_range((value), (minimum), (maximum), __FILE__, __LINE__)

#ifdef ASTF_STRIP_PREFIX
#define start_test_suite ::astf::start_test_suite
#define retrieve_results ::astf::retrieve_results
#define start_testing ::astf::start_testing
#define stop_testing ::astf::stop_testing
#define start_group ::astf::start_group
#define end_group ::astf::end_group
#define assert_equal astf_assert_equal
#define assert_approx astf_assert_approx
#define assert_cond astf_assert_cond
#define assert_true astf_assert_true
#define assert_false astf_assert_false
#define assert_null astf_assert_null
#define assert_not_null astf_assert_not_null
#define assert_range astf_assert_range
#endif
