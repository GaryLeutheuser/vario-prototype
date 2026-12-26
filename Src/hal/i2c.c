#include "hal/i2c.h"
#include "board.h"
#include "stm32f407xx.h"
#include <stdbool.h>

static bool flag_matches(volatile uint32_t *reg, uint32_t mask, bool want_set) {
  return (want_set && (*reg & mask)) || (!want_set && !(*reg & mask));
}

// A timeout function used to wait for a given flag during I2C operations.
// This must NEVER be called while interrupts at NUSE_PRIORITY_LEVEL are
// disabled. This relies on SysTick updating the NUSE tick, and with
// those interrupts disabled the timer never moves and you sit forever.
static i2c_status_t i2c_wait_flag(volatile uint32_t *reg, uint32_t mask,
                                  bool want_set, uint32_t timeout_ms) {
  uint32_t start = board_millis();
  while (1) {
    uint32_t now = board_millis();
    if (flag_matches(reg, mask, want_set)) {
      return I2C_OK;
    }
    if (now - start >= timeout_ms) {
      return I2C_ERR_TIMEOUT;
    }
  }
}

void i2c_init(void) {
  // Turn on I2C1 module clock
  RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

  // Configure I2C1
  // Set FREQ to 16 MHz
  I2C1->CR2 |= (UINT32_C(16) << I2C_CR2_FREQ_Pos) & I2C_CR2_FREQ_Msk;
  // Set CCR
  I2C1->CCR |= (UINT32_C(80) << I2C_CCR_CCR_Pos) & I2C_CCR_CCR_Msk;
  // Set TRISE
  I2C1->TRISE = UINT32_C(17); // 1000 ns / 63 ns == 15.87 == 16 + 1 = 17
  // Set controller mode

  // Enable I2C1
  I2C1->CR1 |= I2C_CR1_PE;
}

i2c_status_t i2c_write(uint8_t address, const uint8_t *data, size_t len) {
  // Send start (wait for free bus first)
  while ((I2C1->SR2 & I2C_SR2_BUSY_Msk) != UINT32_C(0)) {
  }
  I2C1->CR1 |= I2C_CR1_START;

  // Wait for SB high
  while ((I2C1->SR1 & I2C_SR1_SB_Msk) == UINT32_C(0)) {
  }

  // Unset LSB of address after shifting left once (write mode) + send
  I2C1->DR = ((uint32_t)address << 1U) & ~UINT32_C(1);

  // Wait for ADDR high
  while ((I2C1->SR1 & I2C_SR1_ADDR_Msk) == UINT32_C(0)) {
  }

  // Read SR2 to clear ADDR
  (void)I2C1->SR2;

  // Transmit data
  for (size_t index = 0; index < len; index++) {
    // Wait for TXE high
    while ((I2C1->SR1 & I2C_SR1_TXE_Msk) == UINT32_C(0)) {
    }
    // Send byte
    I2C1->DR = data[index];
  }

  // Wait for BTF high
  while ((I2C1->SR1 & I2C_SR1_BTF_Msk) == UINT32_C(0)) {
  }
  // Wait for TXE high
  while ((I2C1->SR1 & I2C_SR1_TXE_Msk) == UINT32_C(0)) {
  }

  // Send stop
  I2C1->CR1 |= I2C_CR1_STOP;
  // Ensure STOP takes before moving on
  while ((I2C1->CR1 & I2C_CR1_STOP_Msk) != UINT32_C(0)) {
  }

  return I2C_OK;
}

// Read 1 byte
static i2c_status_t i2c_read_1(uint8_t address, uint8_t *data) {
  // Send start (wait for free bus first)
  while ((I2C1->SR2 & I2C_SR2_BUSY_Msk) != UINT32_C(0)) {
  }
  I2C1->CR1 |= I2C_CR1_START;

  // Poll start
  while ((I2C1->SR1 & I2C_SR1_SB_Msk) == UINT32_C(0)) {
    // wait for SB 1
  }

  // Unset LSB of address after shifting left once (write mode) + send
  I2C1->DR = (uint32_t)((address << 1u) | UINT8_C(1));

  // Wait for ADDR high
  while ((I2C1->SR1 & I2C_SR1_ADDR_Msk) == UINT32_C(0)) {
  }

  // No ACK for 1 byte; make sure of that.
  I2C1->CR1 &= ~I2C_CR1_ACK;

  // Finish clearing ADDR by reading SR2
  (void)I2C1->SR2;

  // Send STOP
  I2C1->CR1 |= I2C_CR1_STOP;

  // Wait for RXNE to indicate data available
  while ((I2C1->SR1 & I2C_SR1_RXNE_Msk) == UINT32_C(0)) {
  }

  // Read data
  data[0] = (uint8_t)(I2C1->DR);

  // Ensure STOP takes before moving on
  while ((I2C1->CR1 & I2C_CR1_STOP_Msk) != UINT32_C(0)) {
  }

  return I2C_OK;
}

// Note that 2-byte reception is unique; see page 845 RM0090 Rev 22
static i2c_status_t i2c_read_2(uint8_t address, uint8_t *data) {
  // Send start (wait for free bus first)
  while ((I2C1->SR2 & I2C_SR2_BUSY_Msk) != UINT32_C(0)) {
  }
  I2C1->CR1 |= I2C_CR1_START;
  // Poll start
  while ((I2C1->SR1 & I2C_SR1_SB_Msk) == UINT32_C(0)) {
    // wait for SB 1
  }

  // Unset LSB of address after shifting left once (write mode) + send
  I2C1->DR = (uint32_t)((address << 1u) | UINT8_C(1));

  // Wait for ADDR high
  while ((I2C1->SR1 & I2C_SR1_ADDR_Msk) == UINT32_C(0)) {
  }

  // Unset ACK + set POS
  I2C1->CR1 &= ~I2C_CR1_ACK;
  I2C1->CR1 |= I2C_CR1_POS;

  // Finish clearing ADDR by reading SR2
  (void)I2C1->SR2;

  // Wait for BTF high
  while ((I2C1->SR1 & I2C_SR1_BTF_Msk) == UINT32_C(0)) {
  }
  // Set STOP
  I2C1->CR1 |= I2C_CR1_STOP;

  // Clear POS to avoid contaminating future I2C usage
  I2C1->CR1 &= ~I2C_CR1_POS;

  // Read data (DR + shift register behind it are ready)
  data[0] = (uint8_t)I2C1->DR;
  data[1] = (uint8_t)I2C1->DR;

  // Ensure STOP takes before moving on
  while ((I2C1->CR1 & I2C_CR1_STOP_Msk) != UINT32_C(0)) {
  }

  return I2C_OK;
}

// Read n > 2 bytes
static i2c_status_t i2c_read_n(uint8_t address, uint8_t *data, size_t len) {
  i2c_status_t err = I2C_OK;
  err = i2c_wait_flag(&(I2C1->SR2), I2C_SR2_BUSY_Msk, false, 5);
  if (err != I2C_OK) {
    return I2C_ERR_BUSY;
  }

  I2C1->CR1 |= I2C_CR1_START;
  // Poll start
  while ((I2C1->SR1 & I2C_SR1_SB_Msk) == UINT32_C(0)) {
    // wait for SB 1
  }

  // Unset LSB of address after shifting left once (write mode) + send
  I2C1->DR = (uint32_t)((address << 1u) | UINT8_C(1));

  // Wait for ADDR high
  while ((I2C1->SR1 & I2C_SR1_ADDR_Msk) == UINT32_C(0)) {
  }

  // Set ACK
  I2C1->CR1 |= I2C_CR1_ACK_Msk;

  // Finish clearing ADDR by reading SR2
  (void)I2C1->SR2;

  size_t i = 0;
  // From the N-2 data reception, we need to initiate a special
  // procedure to avoid racing the ack pulse. See RM0090 rev 22
  // page 845-846. So for earlier bytes it is business as usual.
  while (i < len - 3) {
    // Wait for BTF high
    while ((I2C1->SR1 & I2C_SR1_BTF_Msk) == UINT32_C(0)) {
    }

    data[i++] = (uint8_t)I2C1->DR;
  }

  // Time for the closing ceremony.
  // Wait for BTF high
  while ((I2C1->SR1 & I2C_SR1_BTF_Msk) == UINT32_C(0)) {
  }
  // Set ACK low
  I2C1->CR1 &= ~I2C_CR1_ACK;
  // Read byte N-2
  data[i++] = (uint8_t)I2C1->DR;

  // Wait for BTF high
  while ((I2C1->SR1 & I2C_SR1_BTF_Msk) == UINT32_C(0)) {
  }
  // Set STOP
  I2C1->CR1 |= I2C_CR1_STOP;

  // Read byte N-1
  data[i++] = (uint8_t)I2C1->DR;
  // Read byte N
  data[i++] = (uint8_t)I2C1->DR;

  // Ensure STOP takes before moving on
  while ((I2C1->CR1 & I2C_CR1_STOP_Msk) != UINT32_C(0)) {
  }

  return I2C_OK;
}

i2c_status_t i2c_read(uint8_t address, uint8_t *data, size_t len) {
  // Three cases:
  // 1. Read one byte
  // 2. Read two bytes
  // 3. Read n > 2 bytes
  // This peripheral is touchy, so these different cases
  // are split up in order to make the behavior easy to understand,
  // modify, and validate.

  if (len == (size_t)(1)) {
    i2c_read_1(address, data);
  } else if (len == (size_t)(2)) {
    i2c_read_2(address, data);
  } else if (len > (size_t)(2)) {
    i2c_read_n(address, data, len);
  } else {
    return I2C_ERR_PARAM;
  }

  return I2C_OK;
}
