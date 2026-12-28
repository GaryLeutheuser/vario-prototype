#ifndef VARIO_MS5611_INTERNAL_H
#define VARIO_MS5611_INTERNAL_H

// Internal to the MS5611 driver: only ms5611.c and its host tests include
// this. These are pure functions (no I/O), declared here rather than static
// so tests/test_ms5611.c can call them. Everyone else uses drivers/ms5611.h.

#include <stdint.h>

// CRC-4 of the PROM as described in AN520. Temporarily modifies n_prom[7]
// while computing, and restores it before returning.
uint8_t ms5611_crc4(uint16_t n_prom[8]);

// First- and second-order compensation from the datasheet (pages 8-9).
// prom is the PROM as read after reset, with C1-C6 at prom[1]-prom[6].
// d1 and d2 are the raw pressure and temperature conversions.
// Outputs pressure in 0.01 mbar (Pa) and temperature in 0.01 deg C.
void ms5611_compensate(const uint16_t prom[8], uint32_t d1, uint32_t d2,
                       int32_t *pressure, int32_t *temp);

#endif
