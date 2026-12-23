// Host tests for the Wi-Fi join decisions and the reconnect counter (fork #64).

#include <unity.h>

#include "mhi_wifi_sm.h"

void setUp(void) {}
void tearDown(void) {}

static const uint32_t kDeadline = 30000;

static MhiWifiStep decide(int status, bool link, int scan = 0, uint32_t scan_waited = 0, uint32_t waited = 0) {
  return mhi_wifi_decide(status, link, scan, scan_waited, kDeadline, waited);
}

static void test_a_joined_or_timed_out_unit_starts_a_scan(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_START_SCAN, decide(MHI_WIFI_OK, true));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_START_SCAN, decide(MHI_WIFI_OK, false));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_START_SCAN, decide(MHI_WIFI_TIMEOUT, false));
}

static void test_a_scan_that_is_running_is_left_alone(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_NONE, decide(MHI_WIFI_SCANNING, false, /*WIFI_SCAN_RUNNING*/ -1, 5000));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_NONE, decide(MHI_WIFI_SCANNING, true, -1, kDeadline));  // at the deadline, not past it
}

// scanNetworksAsync() can refuse to start, and then the callback never comes:
// a failed scan, or one still running well past the deadline, connects without it.
static void test_a_scan_that_never_comes_connects_without_it(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_SCAN_GAVE_UP, decide(MHI_WIFI_SCANNING, false, /*WIFI_SCAN_FAILED*/ -2, 100));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_SCAN_GAVE_UP, decide(MHI_WIFI_SCANNING, true, -1, kDeadline + 1));
}

static void test_a_finished_scan_for_a_stronger_ap_leaves_the_link_alone(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_SCAN_DONE, decide(MHI_WIFI_SCANNING_DONE, true));
}

static void test_a_join_attempt_succeeds_or_times_out_after_more_than_ten_seconds(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_CONNECTED, decide(MHI_WIFI_ONGOING, true, 0, 0, 0));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_CONNECTED, decide(MHI_WIFI_ONGOING, true, 0, 0, 60000));  // up beats the timeout
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_NONE, decide(MHI_WIFI_ONGOING, false, 0, 0, 10000));      // exactly 10 s: still waiting
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_TIMED_OUT, decide(MHI_WIFI_ONGOING, false, 0, 0, 10001));
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_NONE, decide(MHI_WIFI_ONGOING, false, 0, 0, 0));
}

// The state numbers are support.h's; an unknown one does nothing.
static void test_an_unknown_state_does_nothing(void) {
  TEST_ASSERT_EQUAL(MHI_WIFI_STEP_NONE, decide(9, true));
}

static int attempts_until_reset(MhiWifiReset* r) {
  int n = 0;
  while (!mhi_wifi_reset_due(r)) n++;
  return n;
}

static void test_wifi_resets_come_after_twice_as_many_attempts_each_time(void) {
  MhiWifiReset r = {0, 0};
  const int want[] = {10, 20, 40, 80, 160, 320, 320};
  for (int w : want) TEST_ASSERT_EQUAL_INT(w, attempts_until_reset(&r));
}

static void test_a_good_connect_starts_the_wifi_resets_over(void) {
  MhiWifiReset r = {0, 0};
  attempts_until_reset(&r);
  for (int i = 0; i < 5; i++) mhi_wifi_reset_due(&r);
  mhi_wifi_reset_clear(&r);
  TEST_ASSERT_EQUAL_INT(10, attempts_until_reset(&r));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_a_joined_or_timed_out_unit_starts_a_scan);
  RUN_TEST(test_a_scan_that_is_running_is_left_alone);
  RUN_TEST(test_a_scan_that_never_comes_connects_without_it);
  RUN_TEST(test_a_finished_scan_for_a_stronger_ap_leaves_the_link_alone);
  RUN_TEST(test_a_join_attempt_succeeds_or_times_out_after_more_than_ten_seconds);
  RUN_TEST(test_an_unknown_state_does_nothing);
  RUN_TEST(test_wifi_resets_come_after_twice_as_many_attempts_each_time);
  RUN_TEST(test_a_good_connect_starts_the_wifi_resets_over);
  return UNITY_END();
}
