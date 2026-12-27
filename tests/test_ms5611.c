#include "drivers/ms5611.h"
#include "unity.h"

void test_crc4(void) {
  // Test vector and result is from AN520_004 from measurement specialties.
  uint16_t prom[8] = {0x3132, 0x3334, 0x3536, 0x3738,
                      0x3940, 0x4142, 0x4344, 0x4500};
  uint8_t expected_crc = 0x0B;
  TEST_ASSERT_EQUAL_HEX8(expected_crc, ms5611_crc4(prom));
}
