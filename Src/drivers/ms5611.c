#include "drivers/ms5611.h"
#include "board.h"
#include "hal/i2c.h"
#include "hal/uart.h"
#include "stm32f407xx.h"
#include <stdint.h>

static const uint8_t MS5611_ADDR = UINT8_C(0x77);

ms5611_status_t ms5611_init(void) {
  // Send reset sequence - MS5611 page 12
  const uint8_t reset_command = UINT8_C(0x1E);
  i2c_status_t i2c_err = i2c_write(MS5611_ADDR, &reset_command, 1);
  if (i2c_err != I2C_OK) {
    return MS5611_ERR_BUS;
  }

  // Wait for at least 2.8 ms to reset (MS5611 datasheet page 10)
  board_delay_ms(3);

  // Zero nprom variable
  uint16_t nprom[8];
  for (uint8_t i = 0; i < UINT8_C(8); i++) {
    nprom[i] = 0x0000;
  }

  // Compute actual PROM of factory written data
  ms5611_status_t ms5611_err = ms5611_read_PROM(nprom);
  if (ms5611_err != MS5611_OK) {
    return MS5611_ERR_BUS;
  }

  uint8_t stored_crc = (uint8_t)(nprom[7] & 0xFU);
  uart_puts("Stored MS5611 CRC: ");
  uart_put_hex32(stored_crc);
  uart_puts("\r\n");

  uint8_t test_crc = ms5611_crc4(nprom);

  uart_puts("Computed MS5611 CRC: ");
  uart_put_hex32(test_crc);
  uart_puts("\r\n");

  if (test_crc != stored_crc) {
    uart_puts("MS5611 Debug Output Failed!\r\n");
    return MS5611_ERR_CRC;
  }

  return MS5611_OK;
}

static ms5611_status_t ms5611_read_PROM_value(const uint8_t address,
                                              uint16_t *const data) {
  // Retrieve desired PROM data - ms5611 page 12

  // Set PROM Read Mode for given address
  // Command is 0xA<3-bit addr>0
  const uint8_t command =
      (uint8_t)(UINT32_C(0xA0) | (((uint32_t)address << 1u) & UINT32_C(0x1E)));
  i2c_write(MS5611_ADDR, &command, 1);

  uint8_t buf[2];
  i2c_read(MS5611_ADDR, buf, 2);

  *data = (uint16_t)(((uint16_t)buf[0] << 8) | (uint16_t)buf[1]);

  return MS5611_OK;
}

ms5611_status_t ms5611_read_PROM(uint16_t data[8]) {
  for (uint8_t addr = 0; addr < UINT8_C(8); addr++) {
    ms5611_status_t err = ms5611_read_PROM_value(addr, &(data[addr]));
    if (err != MS5611_OK) {
      return MS5611_ERR_BUS;
    }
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

uint32_t ms5611_pressure_read(void) {
  uint8_t command = (uint8_t)(0x48); // start pressure conversion
  i2c_write(MS5611_ADDR, &command, 1);
  board_delay_ms(10); // block for now
  command = 0x00;     // ADC read
  i2c_write(MS5611_ADDR, &command, 1);
  uint8_t data[3];
  i2c_read(MS5611_ADDR, data, 3);
  uint32_t value = ((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) |
                   ((uint32_t)data[2]);
  return value;
}

uint32_t ms5611_temperature_read(void) {
  uint8_t command = (uint8_t)(0x58); // start temperature conversion
  i2c_write(MS5611_ADDR, &command, 1);
  board_delay_ms(10); // block for now
  command = 0x00;     // ADC read
  i2c_write(MS5611_ADDR, &command, 1);
  uint8_t data[3];
  i2c_read(MS5611_ADDR, data, 3);
  uint32_t value = ((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) |
                   ((uint32_t)data[2]);
  return value;
}

void ms5611_test_read(void) {
  uint8_t command = (uint8_t)(0x58); // start temperature conversion
  i2c_write(MS5611_ADDR, &command, 1);
  board_delay_ms(10); // block for now
  command = 0x00;     // ADC read
  i2c_write(MS5611_ADDR, &command, 1);
  uint8_t data[16];
  i2c_read(MS5611_ADDR, data, 16);
}
