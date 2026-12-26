#ifndef VARIO_I2C_H
#define VARIO_I2C_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
  I2C_OK = 0,
  I2C_ERR_NACK_ADDR = 1,
  I2C_ERR_NACK_DATA = 2,
  I2C_ERR_TIMEOUT = 3,
  I2C_ERR_BUS = 4,
  I2C_ERR_BUSY = 5,
  I2C_ERR_PARAM = 6
} i2c_status_t;

// Initialize I2C1 @ 100 kHz
void i2c_init(void);

// Note: addresses must be the 7-bit I2C device address. MSB will be discarded.
// The functions handle adding the R/W bit.

// Bytes written from data pointer
i2c_status_t i2c_write(uint8_t address, const uint8_t *data, size_t len);

// Bytes read to data pointer
i2c_status_t i2c_read(uint8_t address, uint8_t *data, size_t len);

#endif
