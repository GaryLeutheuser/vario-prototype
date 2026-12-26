#include "board.h"
#include "hal/gpio.h"
#include "stm32f407xx.h"
#include <stdint.h>

// Begin order matters
#include <nuse_config.h>

#include <nuse_codes.h>

#include <nuse_types.h>

#include <nuse_data.h>

#include <nuse_prototypes.h>
// End order matters

// 16 MHz HSI / 16000 = 1 kHz, matching the NUSE tick.
#define SYSTICK_RELOAD_1MS UINT32_C(15999)

void board_init(void) {
  // I2C1 - PB8: SCL, PB9: SDA
  gpio_config_af(GPIOB, 8, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);
  gpio_config_af(GPIOB, 9, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);

  // USART2.
  // AF7 on PA2 - TX and PA3 - RX
  gpio_config_af(GPIOA, 2, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, 3, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);

#ifdef ENABLE_PENDSV_TRACE
  // Logic analyzer trace pins, driven by the NUSE port and SysTick_Handler:
  // PE4: SysTick ISR, PE5: PendSV, PE6-7: active task index.
  for (uint32_t pin = 4U; pin <= 7U; pin++) {
    gpio_config_output(GPIOE, pin, GPIO_NO_PULL, GPIO_PUSH_PULL);
  }
#endif

  // SysTick: 1 ms period on the processor clock, counter running but
  // interrupt off. board_delay_ms() polls it before the scheduler starts;
  // board_start_tick() turns the interrupt on for NUSE.
  SysTick->LOAD = SYSTICK_RELOAD_1MS;
  SysTick->VAL = 0U;
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

void board_delay_ms(uint32_t ms) {
  // COUNTFLAG sets each time the counter wraps (every 1 ms) and clears on
  // read, so each set read is one elapsed millisecond.
  (void)SysTick->CTRL; // clear a stale COUNTFLAG
  for (uint32_t elapsed = 0U; elapsed < ms;) {
    if ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) != 0U) {
      elapsed++;
    }
  }
}

void board_start_tick(void) {
  SysTick->VAL = 0U;
  SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
}

uint32_t board_millis(void) { return (uint32_t)NUSE_Clock_Retrieve(); }
