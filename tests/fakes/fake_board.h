#ifndef VARIO_TESTS_FAKE_BOARD_H
#define VARIO_TESTS_FAKE_BOARD_H

// Test controls for the fake board_millis().
//
// Each call to board_millis() returns the current fake time, then advances
// it by `step`. After fake_board_reset() time starts at 0 with step 1, so
// timeouts always expire (a step of 0 would make them hang).

#include <stdint.h>

// Called inside board_millis() with the call number (0 for the first call)
// and the time about to be returned. Use it to change a fake register
// partway through a wait, like hardware setting a flag.
typedef void (*fake_board_millis_hook_t)(uint32_t call, uint32_t now);

// Back to the defaults: time 0, step 1, no hook, call count 0.
void fake_board_reset(void);

void fake_board_set_millis(uint32_t start, uint32_t step);
void fake_board_set_millis_hook(fake_board_millis_hook_t hook);

// Number of board_millis() calls since the last reset.
uint32_t fake_board_millis_calls(void);

#endif
