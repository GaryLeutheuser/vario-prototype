// Host stand-ins for board.h: no hardware, and time only moves when
// board_millis() is called (see fake_board.h).
#include "fake_board.h"
#include "board.h"

static uint32_t millis_now;
static uint32_t millis_step = 1u;
static uint32_t millis_calls;
static fake_board_millis_hook_t millis_hook;

void fake_board_reset(void) {
  millis_now = 0u;
  millis_step = 1u;
  millis_calls = 0u;
  millis_hook = 0;
}

void fake_board_set_millis(uint32_t start, uint32_t step) {
  millis_now = start;
  millis_step = step;
}

void fake_board_set_millis_hook(fake_board_millis_hook_t hook) {
  millis_hook = hook;
}

uint32_t fake_board_millis_calls(void) { return millis_calls; }

void board_init(void) {}

void board_led_set(bool on) {}

void board_delay_ms(uint32_t ms) {}

void board_start_tick(void) {}

uint32_t board_millis(void) {
  const uint32_t now = millis_now;
  if (millis_hook != 0) {
    millis_hook(millis_calls, now);
  }
  millis_calls++;
  millis_now += millis_step; // unsigned: wraps past UINT32_MAX like the tick
  return now;
}
