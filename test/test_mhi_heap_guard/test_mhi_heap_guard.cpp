// Host tests for the low-heap restart (issue #71).

#include <unity.h>

#include "mhi_heap_guard.h"

void setUp(void) {}
void tearDown(void) {}

static const uint32_t kLimit = 8192, kHour = 3600000, kLow = 300000;

static void test_a_lasting_low_heap_restarts_an_idle_unit(void) {
  MhiHeapGuard g = {};
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour, 8191, kLimit, kLow, true));
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour + kLow - 1, 8191, kLimit, kLow, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, kHour + kLow, 8191, kLimit, kLow, true));
}

static void test_the_limit_itself_is_enough_heap(void) {
  MhiHeapGuard g = {};
  mhi_heap_restart_due(&g, kHour, kLimit, kLimit, kLow, true);
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour + kLow, kLimit, kLimit, kLow, true));
}

static void test_a_short_recovery_starts_the_wait_over(void) {
  MhiHeapGuard g = {};
  mhi_heap_restart_due(&g, kHour, 7000, kLimit, kLow, true);
  mhi_heap_restart_due(&g, kHour + 200000, 9000, kLimit, kLow, true);
  mhi_heap_restart_due(&g, kHour + 201000, 7000, kLimit, kLow, true);
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour + 201000 + kLow - 1, 7000, kLimit, kLow, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, kHour + 201000 + kLow, 7000, kLimit, kLow, true));
}

static void test_a_busy_unit_is_never_restarted(void) {
  MhiHeapGuard g = {};
  for (uint32_t t = 0; t <= 2 * kHour; t += 1000) TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, t, 1000, kLimit, kLow, false));
  // Switched off: the wait starts then, not when the heap got low.
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, 2 * kHour + 1000, 1000, kLimit, kLow, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, 2 * kHour + 1000 + kLow, 1000, kLimit, kLow, true));
}

static void test_no_restart_in_the_first_hour(void) {
  MhiHeapGuard g = {};
  for (uint32_t t = 0; t < kHour; t += 1000) TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, t, 1000, kLimit, kLow, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, kHour, 1000, kLimit, kLow, true));
}

static void test_the_wait_survives_the_millis_wrap(void) {
  MhiHeapGuard g = {};
  const uint32_t start = 0xFFFFF000u;
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, start, 7000, kLimit, kLow, true));
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, start + kLow - 1, 7000, kLimit, kLow, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, start + kLow, 7000, kLimit, kLow, true));
}

static void test_limit_0_turns_it_off(void) {
  MhiHeapGuard g = {};
  mhi_heap_restart_due(&g, kHour, 0, 0, kLow, true);
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour + kLow, 0, 0, kLow, true));
}

// The urgent guard: main.cpp passes the largest block, a shorter wait, and
// "allowed" whatever the AC does.
static void test_the_wait_is_the_callers(void) {
  MhiHeapGuard g = {};
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour, 4095, 4096, MHI_HEAP_URGENT_MS, true));
  TEST_ASSERT_FALSE(mhi_heap_restart_due(&g, kHour + 59999, 4095, 4096, MHI_HEAP_URGENT_MS, true));
  TEST_ASSERT_TRUE(mhi_heap_restart_due(&g, kHour + 60000, 4095, 4096, MHI_HEAP_URGENT_MS, true));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_a_lasting_low_heap_restarts_an_idle_unit);
  RUN_TEST(test_the_limit_itself_is_enough_heap);
  RUN_TEST(test_a_short_recovery_starts_the_wait_over);
  RUN_TEST(test_a_busy_unit_is_never_restarted);
  RUN_TEST(test_no_restart_in_the_first_hour);
  RUN_TEST(test_the_wait_survives_the_millis_wrap);
  RUN_TEST(test_limit_0_turns_it_off);
  RUN_TEST(test_the_wait_is_the_callers);
  return UNITY_END();
}
