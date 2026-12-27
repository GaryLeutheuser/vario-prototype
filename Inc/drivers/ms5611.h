#include <stdint.h>

typedef enum {
  MS5611_OK = 0,
  MS5611_ERR_CRC = 1,
  MS5611_ERR_BUS = 2
} ms5611_status_t;

// Reset the MS5611 and read its PROM. Call before NUSE_Scheduler();
// it busy-waits on SysTick (see board_delay_ms()).
ms5611_status_t ms5611_init(void);

// Read all PROM values from MS5611 into the provided data
ms5611_status_t ms5611_read_PROM(uint16_t data[8]);

uint8_t ms5611_crc4(uint16_t n_prom[8]);

uint32_t ms5611_pressure_read(void);
uint32_t ms5611_temperature_read(void);

void ms5611_test_read(void);
