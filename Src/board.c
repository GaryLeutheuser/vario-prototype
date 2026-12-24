#include "board.h"
#include "hal/gpio.h"
#include "stm32f407xx.h"
#include <stdint.h>

// 16 MHz HSI / 16000 = 1 kHz, matching the NUSE tick.
#define SYSTICK_RELOAD_1MS UINT32_C(15999)

void board_init(void) {
  // I2C1 - PB8: SCL, PB9: SDA
  gpio_config_af(GPIOB, 8, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);
  gpio_config_af(GPIOB, 9, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);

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
