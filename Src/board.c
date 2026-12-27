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

// DISC1 pin map
#define I2C1_SCL_PIN 8u      // PB8, AF4
#define I2C1_SDA_PIN 9u      // PB9, AF4
#define USART2_TX_PIN 2u     // PA2, AF7 (to FTDI RX)
#define USART2_RX_PIN 3u     // PA3, AF7 (from FTDI TX)
#define CS43L22_RESET_PIN 4u // PD4, active low
#define LED_ORANGE_PIN 13u   // PD13

void board_init(void) {
  // DISC1 has a CS43L22 on the I2C1 bus, which we use for the MS5611. Hold it
  // in reset to avoid contention.
  gpio_config_output(GPIOD, CS43L22_RESET_PIN, GPIO_NO_PULL, GPIO_PUSH_PULL);
  gpio_write_pin(GPIOD, CS43L22_RESET_PIN, false);

  // I2C1 - PB8: SCL, PB9: SDA
  gpio_config_af(GPIOB, I2C1_SCL_PIN, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);
  gpio_config_af(GPIOB, I2C1_SDA_PIN, 4, GPIO_PULL_UP, GPIO_OPEN_DRAIN);

  // USART2.
  // AF7 on PA2 - TX and PA3 - RX
  gpio_config_af(GPIOA, USART2_TX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);
  gpio_config_af(GPIOA, USART2_RX_PIN, 7, GPIO_PULL_UP, GPIO_PUSH_PULL);

  // Orange user LED, starts off.
  gpio_config_output(GPIOD, LED_ORANGE_PIN, GPIO_NO_PULL, GPIO_PUSH_PULL);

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

void board_led_set(bool on) { gpio_write_pin(GPIOD, LED_ORANGE_PIN, on); }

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
