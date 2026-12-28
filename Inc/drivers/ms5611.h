#ifndef VARIO_MS5611_H
#define VARIO_MS5611_H

#include <stdint.h>

typedef enum {
  MS5611_OK = 0,
  MS5611_ERR_CRC = 1,
  MS5611_ERR_BUS = 2
} ms5611_status_t;

// Reset the MS5611 and read its PROM. Call before NUSE_Scheduler();
// it busy-waits on SysTick (see board_delay_ms()).
ms5611_status_t ms5611_init(void);

// Reads and compensates both pressure and temperature.
// They are returned as 0.01 mbar (Pa) and 0.01 deg C formats.
// Blocks for around 20 ms minimum due to conversion delays.
// Single caller only, NOT re-entrant.
//
// Must call ms5611_init() before calling.
ms5611_status_t ms5611_read(int32_t *pressure, int32_t *temp);

#endif
