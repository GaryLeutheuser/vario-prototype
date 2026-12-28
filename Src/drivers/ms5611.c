#include "drivers/ms5611.h"
#include "board.h"
#include "hal/i2c.h"
#include "hal/uart.h"
#include "ms5611_internal.h"
#include <stdint.h>

static const uint8_t MS5611_ADDR = UINT8_C(0x77);
static uint16_t MS5611_PROM[8];

static ms5611_status_t ms5611_read_PROM_value(const uint8_t address,
                                              uint16_t *const data) {
  // Retrieve desired PROM data - ms5611 page 12

  // Set PROM Read Mode for given address
  // Command is 0xA<3-bit addr>0
  const uint8_t command =
      (uint8_t)(UINT32_C(0xA0) | (((uint32_t)address << 1u) & UINT32_C(0x1E)));
  i2c_status_t err = i2c_write(MS5611_ADDR, &command, 1);
  if (err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  uint8_t buf[2];
  err = i2c_read(MS5611_ADDR, buf, 2);
  if (err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  *data = (uint16_t)(((uint16_t)buf[0] << 8) | (uint16_t)buf[1]);

  return MS5611_OK;
}

static ms5611_status_t ms5611_read_PROM(uint16_t data[8]) {
  for (uint8_t addr = 0; addr < UINT8_C(8); addr++) {
    ms5611_status_t err = ms5611_read_PROM_value(addr, &(data[addr]));
    if (err != MS5611_OK) {
      return MS5611_ERR_BUS;
    }
  }

  return MS5611_OK;
}

ms5611_status_t ms5611_init(void) {
  // Send reset sequence - MS5611 page 12
  const uint8_t reset_command = UINT8_C(0x1E);
  i2c_status_t i2c_err = i2c_write(MS5611_ADDR, &reset_command, 1);
  if (i2c_err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  // Wait for at least 2.8 ms to reset (MS5611 datasheet page 10)
  board_delay_ms(3);

  // Compute actual PROM of factory written data
  ms5611_status_t ms5611_err = ms5611_read_PROM(MS5611_PROM);
  if (ms5611_err != MS5611_OK) {
    return MS5611_ERR_BUS;
  }

  uint8_t stored_crc = (uint8_t)(MS5611_PROM[7] & 0xFU);
  uart_puts("Stored MS5611 CRC: ");
  uart_put_hex32(stored_crc);
  uart_puts("\r\n");

  uint8_t test_crc = ms5611_crc4(MS5611_PROM);

  uart_puts("Computed MS5611 CRC: ");
  uart_put_hex32(test_crc);
  uart_puts("\r\n");

  if (test_crc != stored_crc) {
    uart_puts("MS5611 Debug Output Failed!\r\n");
    return MS5611_ERR_CRC;
  }

  return MS5611_OK;
}

// Taken from AN520: Application note for ms5611, which details
// how the MS5611 PROM CRC is computed.
uint8_t ms5611_crc4(uint16_t n_prom[8]) {
  uint32_t cnt;      // simple counter
  uint32_t n_rem;    // crc remainder
  uint32_t crc_read; // original value of the crc
  uint8_t n_bit;
  n_rem = UINT8_C(0x00);

  // Save crc_read
  crc_read = n_prom[7];

  // CRC byte is replaced by 0
  n_prom[7] = (UINT16_C(0xFF00) & (n_prom[7]));

  // For each byte
  for (cnt = 0; cnt < 16u; cnt++) {
    if ((cnt % 2u) == 1u) {
      n_rem ^= (unsigned short)((n_prom[cnt >> 1]) & UINT16_C(0x00FF));
    } else {
      n_rem ^= (unsigned short)(n_prom[cnt >> 1] >> 8);
    }

    for (n_bit = 8; n_bit > UINT8_C(0); n_bit--) {
      if ((n_rem & (UINT32_C(0x8000))) != UINT32_C(0)) {
        n_rem = (n_rem << 1) ^ UINT32_C(0x3000);
      } else {
        n_rem = (n_rem << 1);
      }
    }
  }

  // Final 4-bit remainder is CRC code
  n_rem = (UINT32_C(0x000F) & (n_rem >> 12));

  // Restore crc_read
  n_prom[7] = (uint16_t)crc_read;
  return (uint8_t)(n_rem ^ UINT32_C(0x0));
}

static ms5611_status_t convert_and_read(uint8_t cmd, uint32_t *raw) {
  // Start conversion
  i2c_status_t err = i2c_write(MS5611_ADDR, &cmd, 1);
  if (err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  // Block for now
  board_delay_ms(10);

  // ADC read
  const uint8_t adc_read = 0x00;
  err = i2c_write(MS5611_ADDR, &adc_read, 1);
  if (err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  // Read
  uint8_t buf[3];
  err = i2c_read(MS5611_ADDR, buf, 3);
  if (err != I2C_OK) {
    return MS5611_ERR_BUS;
  }
  *raw =
      ((uint32_t)buf[0] << 16) | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2]);

  if (*raw == 0UL) {
    return MS5611_ERR_BUS;
  }

  return MS5611_OK;
}

// See MS5611-01BA03 Sensor Solutions datasheet, page 8 and 9.
// prom is expected to be the current values of the MS5611's PROM, read
// after reset and verified by CRC.
void ms5611_compensate(const uint16_t prom[8], uint32_t d1, uint32_t d2,
                       int32_t *pressure, int32_t *temp) {
  uint16_t C1 = prom[1];
  uint16_t C2 = prom[2];
  uint16_t C3 = prom[3];
  uint16_t C4 = prom[4];
  uint16_t C5 = prom[5];
  uint16_t C6 = prom[6];

  // Difference between actual and reference temperature:
  // dT = D2 - C5 * 2^8
  const int32_t dT = (int32_t)d2 - (int32_t)C5 * 256;

  // Actual temperature in 0.01 deg C: TEMP = 2000 + dT * C6 / 2^23
  *temp = (int32_t)(2000 + (int64_t)dT * C6 / 8388608);

  // Below 2000 (20.00 C), use a second order compensation.
  int32_t t2 = 0;
  int64_t off2 = 0;
  int64_t sens2 = 0;
  // Low temperature handling.
  if (*temp < 2000) {
    t2 = (int32_t)(((int64_t)dT * dT) / (2147483648));
    off2 = 5 * ((int64_t)(*temp - 2000) * (*temp - 2000)) / 2;
    sens2 = 5 * ((int64_t)(*temp - 2000) * (*temp - 2000)) / 4;
    // Very low temperature handling.
    if (*temp < -1500) {
      off2 = off2 + 7 * ((int64_t)(*temp + 1500) * (*temp + 1500));
      sens2 = sens2 + 11 * ((int64_t)(*temp + 1500) * (*temp + 1500)) / 2;
    }
  }

  // Offset and sensitivity at actual temperature:
  // OFF  = C2 * 2^16 + C4 * dT / 2^7
  // SENS = C1 * 2^15 + C3 * dT / 2^8
  int64_t off = (int64_t)C2 * 65536 + (int64_t)C4 * dT / 128;
  int64_t sens = (int64_t)C1 * 32768 + (int64_t)C3 * dT / 256;

  // Account for any second-order compensation.
  off -= off2;
  sens -= sens2;

  // Temperature compensated pressure in 0.01 mbar:
  // P = (D1 * SENS / 2^21 - OFF) / 2^15
  *pressure = (int32_t)(((int64_t)d1 * sens / 2097152 - off) / 32768);
  // Account for any second-order compensation.
  *temp -= t2;
}

ms5611_status_t ms5611_read(int32_t *pressure, int32_t *temp) {
  uint32_t raw_pressure, raw_temperature;
  ms5611_status_t err = convert_and_read(0x48, &raw_pressure);
  if (err != MS5611_OK) {
    return MS5611_ERR_BUS;
  }

  err = convert_and_read(0x58, &raw_temperature);
  if (err != MS5611_OK) {
    return MS5611_ERR_BUS;
  }

  ms5611_compensate(MS5611_PROM, raw_pressure, raw_temperature, pressure, temp);

  return MS5611_OK;
}
