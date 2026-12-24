#include "board.h"
#include "drivers/ms5611.h"
#include "hal/gpio.h"
#include "hal/i2c.h"
#include "priority.h"
#include "stm32f407xx.h"
#include <stdbool.h>
#include <stdint.h>

// These includes have to be in this order to resolve definitions correctly.
// They are spaced out so that the formatter leaves them alone.

// Start of order matters.
#include "nuse_config.h"

#include "nuse_codes.h"

#include "nuse_types.h"

#include "nuse_data.h"

#include "nuse_prototypes.h"
// End of order matters.

// Task 0 (see nuse_config/nuse_config.c)
void NUSE_Blinky_Task(void) {
  bool led_state = false;
  for (;;) {
    if (led_state) {
      orangeLedOff();
      led_state = false;
    } else {
      orangeLedOn();
      led_state = true;
    }
    NUSE_Task_Sleep(1000);
  }
}

// Task 1: lowest priority, runs when nothing else is ready.
void NUSE_Idle_Task(void) {
  for (;;) {
    // cppcheck-suppress misra-c2012-17.3 ; macro, see tool-defects.md TD-001
    // __WFI();
  }
}

// SysTick drives the NUSE tick.
void SysTick_Handler(void) { NUSE_Real_Time_Clock_ISR(); }

int main(void) {
  NUSE_Init(); // initialize kernel data

  // User initialization
  initLed();

  board_init();
  i2c_init();

  // ms5611_init();

  // SysTick shares the NUSE level so its ISR is masked by NUSE critical
  // sections; PendSV is lowest (15) so switches never interrupt other ISRs.
  NVIC_SetPriority(SysTick_IRQn, NUSE_PRIORITY_LEVEL);
  NVIC_SetPriority(PendSV_IRQn, 15U);
  board_start_tick();

  NUSE_Scheduler(); // start tasks; does not return
}
