#include "board.h"
#include "drivers/ms5611.h"
#include "hal/gpio.h"
#include "hal/i2c.h"
#include "hal/uart.h"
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

#define UART_SEM 0
#define UART_TIMER 0

// Runs when the UART application timer expires.
// SysTick's handler runs this in an ISR context
// at NUSE_PRIORITY_LEVEL so it's safe to call
// NUSE APIs such as semaphore release.
void UART_Timer_Expired(U8 param) {
  (void)param;
  (void)NUSE_Semaphore_Release(UART_SEM);
}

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

void NUSE_UART_Task(void) {
  (void)NUSE_Timer_Control(UART_TIMER, NUSE_ENABLE_TIMER);
  uint32_t i = 0;
  for (;;) {
    (void)NUSE_Semaphore_Obtain(UART_SEM, NUSE_SUSPEND);
    uart_puts("Hello, world! ");
    uart_put_hex32(i++);
    uart_puts("\r\n");
  }
}

void NUSE_Idle_Task(void) {
  for (;;) {
  }
}

// SysTick drives the NUSE tick.
void SysTick_Handler(void) {
#ifdef ENABLE_PENDSV_TRACE
  GPIOE->BSRR = GPIO_BSRR_BS4; // PE4 High
#endif
  NUSE_Real_Time_Clock_ISR();
#ifdef ENABLE_PENDSV_TRACE
  GPIOE->BSRR = GPIO_BSRR_BR4; // PE4 Low
#endif
}

int main(void) {
  NUSE_Init(); // initialize kernel data

  // User initialization
  board_init();

  // SysTick shares the NUSE level so its ISR is masked by NUSE critical
  // sections; PendSV is lowest (15) so switches never interrupt other ISRs.
  NVIC_SetPriority(SysTick_IRQn, NUSE_PRIORITY_LEVEL);
  NVIC_SetPriority(PendSV_IRQn, 15U);
  board_start_tick();

  initLed();
  i2c_init();
  uart_init();

  (void)ms5611_init();

  ms5611_pressure_read();
  ms5611_temperature_read();
  ms5611_test_read();

  NUSE_Scheduler(); // start tasks; does not return

  while (1) {
  }
}
