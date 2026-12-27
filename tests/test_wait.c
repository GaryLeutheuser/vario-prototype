#include "fake_board.h"
#include "hal/wait.h"
#include "unity.h"

// Fake register the waits poll. Tests set or clear bits directly, or from a
// fake_board millis hook to change it partway through a wait.
static volatile uint32_t reg;

void setUp(void) {
  fake_board_reset();
  reg = 0u;
}

void test_wait_timeout(void) {
  // Wait with no flag set coming. Should timeout and return false.
  TEST_ASSERT_FALSE(wait_flag(&reg, 0x1, true, 5));
}

static void set_flag_on_call_3(uint32_t call, uint32_t now) {
  if (call == 3u) {
    reg = 0x1u;
  }
}

void test_wait_nominal(void) {
  fake_board_set_millis_hook(set_flag_on_call_3);
  // Flag gets set at 3 ms.
  TEST_ASSERT_TRUE(wait_flag(&reg, 0x1, true, 5));
  // Confirm we're now at 4 ms, ensuring we didn't return before actually set.
  TEST_ASSERT_EQUAL_UINT32(4u, fake_board_millis_calls());
}

void test_wait_wraparound(void) {
  fake_board_set_millis_hook(set_flag_on_call_3);
  fake_board_set_millis(0xFFFFFFFE, 1);
  TEST_ASSERT_TRUE(wait_flag(&reg, 0x1, true, 5));
  TEST_ASSERT_EQUAL_UINT32(4u, fake_board_millis_calls());
}

void test_wait_wraparound_timeout(void) {
  fake_board_set_millis(0xFFFFFFFE, 1);
  TEST_ASSERT_FALSE(wait_flag(&reg, 0x1, true, 5));
  TEST_ASSERT_EQUAL_UINT32(6u, fake_board_millis_calls());
}
