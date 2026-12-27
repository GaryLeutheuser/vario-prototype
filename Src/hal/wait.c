#include "hal/wait.h"
#include "board.h"

static bool flag_matches(const volatile uint32_t *reg, uint32_t mask,
                         bool want_set) {
  return ((*reg & mask) != 0u) == want_set;
}

bool wait_flag(const volatile uint32_t *reg, uint32_t mask, bool want_set,
               uint32_t timeout_ms) {
  const uint32_t start = board_millis();
  while (1) {
    // Sample the time before checking the flag, and judge the timeout with
    // that sample: if we're preempted between the two, a flag that was set
    // in time still counts.
    const uint32_t now = board_millis();
    if (flag_matches(reg, mask, want_set)) {
      return true;
    }
    if (now - start >= timeout_ms) {
      return false;
    }
  }
}
