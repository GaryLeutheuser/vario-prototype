#include "drivers/ms5611_internal.h"
#include "unity.h"

void test_crc4(void) {
  // Test vector and result is from AN520_004 from measurement specialties.
  uint16_t prom[8] = {0x3132, 0x3334, 0x3536, 0x3738,
                      0x3940, 0x4142, 0x4344, 0x4500};
  uint8_t expected_crc = 0x0B;
  TEST_ASSERT_EQUAL_HEX8(expected_crc, ms5611_crc4(prom));
}

// Based on page 8 of MS5611-01BA03 Sensor Solutions datasheet.
// No second-order compensation.
void test_compensate_nominal(void) {
  uint16_t prom[8] = {0, 40127, 36924, 23317, 23282, 33464, 28312, 0};
  int32_t pressure = 0;
  int32_t temp = 0;
  ms5611_compensate(prom, 9085466UL, 8569150UL, &pressure, &temp);
  TEST_ASSERT_EQUAL_INT32(100009, pressure);
  TEST_ASSERT_EQUAL_INT32(2007, temp);
}

// D2 worked backwards from a chosen TEMP of 25.00 deg C, using the datasheet
// C5 and C6: dT = (2500 - 2000) * 2^23 / C6 = 148148,
// D2 = C5 * 2^8 + dT = 8566784 + 148148 = 8714932.
// dT * C6 = 4194366176 here, past INT32_MAX: catches a 32-bit multiply.
void test_compensate_temp_25c(void) {
  uint16_t prom[8] = {0, 40127, 36924, 23317, 23282, 33464, 28312, 0};
  int32_t pressure = 0;
  int32_t temp = 0;
  ms5611_compensate(prom, 9085466UL, 8714932UL, &pressure, &temp);
  // Within 1 to allow for rounding dT to a whole count.
  TEST_ASSERT_INT32_WITHIN(1, 2500, temp);
}

// Second-order vectors from tests/vectors/ms5611_compensate.py (datasheet
// PROM and D1, D2 chosen for a target temperature). Intermediate values are
// listed so a failure can be traced to the step that went wrong.

// Low temperature branch (TEMP < 20 deg C), D2 chosen for about 5 deg C:
// dT = -444437, first-order TEMP = 501, T2 = 91,
// OFF = 2339012341, OFF2 = 5617502, SENS = 1274401312, SENS2 = 2808751.
void test_compensate_second_order_cold(void) {
  uint16_t prom[8] = {0, 40127, 36924, 23317, 23282, 33464, 28312, 0};
  int32_t pressure = 0;
  int32_t temp = 0;
  ms5611_compensate(prom, 9085466UL, 8122347UL, &pressure, &temp);
  TEST_ASSERT_EQUAL_INT32(410, temp);
  TEST_ASSERT_EQUAL_INT32(96908, pressure);
}

// Very low temperature branch (TEMP < -15 deg C) on top of the low one, D2
// chosen for about -25 deg C:
// dT = -1333312, first-order TEMP = -2499, T2 = 827,
// OFF = 2177334311, OFF2 = 57588509, SENS = 1193440771, SENS2 = 30790256.
void test_compensate_second_order_very_cold(void) {
  uint16_t prom[8] = {0, 40127, 36924, 23317, 23282, 33464, 28312, 0};
  int32_t pressure = 0;
  int32_t temp = 0;
  ms5611_compensate(prom, 9085466UL, 7233472UL, &pressure, &temp);
  TEST_ASSERT_EQUAL_INT32(-3326, temp);
  TEST_ASSERT_EQUAL_INT32(89025, pressure);
}

// Garbage in must not mean undefined behaviour. D2 = 1 is the smallest raw
// value the driver accepts (0 is rejected as an early read), far outside the
// sensor's range: first-order TEMP = -26913 (-269 deg C), so
// 5 * (TEMP - 2000)^2 = 4179807845, past INT32_MAX. We don't care about the
// result (the sensor is clearly glitching if we read this), just that we don't
// have undefined behavior handling it.
void test_compensate_extreme_d2_no_overflow(void) {
  uint16_t prom[8] = {0, 40127, 36924, 23317, 23282, 33464, 28312, 0};
  int32_t pressure = 0;
  int32_t temp = 0;
  ms5611_compensate(prom, 9085466UL, 1UL, &pressure, &temp);
  TEST_PASS();
}
