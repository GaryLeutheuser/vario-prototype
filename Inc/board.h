#ifndef VARIO_BOARD_H
#define VARIO_BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);

// Orange user LED (LD3).
void board_led_set(bool on);

// Busy-wait using SysTick. Only for use before NUSE_Scheduler() starts:
// once tasks run, use NUSE_Task_Sleep() instead.
void board_delay_ms(uint32_t ms);

// Enable the SysTick interrupt that drives the NUSE tick.
void board_start_tick(void);

// Retrieve current tick value.
uint32_t board_millis(void);

#endif
