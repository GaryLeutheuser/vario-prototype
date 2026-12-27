// Placeholder I2C for host tests: every call succeeds and reads return zeros.
// Grow this into a scripted fake (record writes, queue read data and errors)
// when the MS5611 tests need it.
#include "hal/i2c.h"
#include <string.h>

void i2c_init(void) {}

i2c_status_t i2c_write(uint8_t address, const uint8_t *data, size_t len) {
  return I2C_OK;
}

i2c_status_t i2c_read(uint8_t address, uint8_t *data, size_t len) {
  memset(data, 0, len);
  return I2C_OK;
}
