/**
 * @file test_battery_charge_percent.cpp
 * @brief Host-based unit tests for battery_charge_percent library.
 */

#include <assert.h>
#include <stdio.h>

#include "battery_charge_percent.h"

// Test configuration matching hardware: VBAT --470k-- ADC --1M-- GND
// R1 (top) = 470kΩ, R2 (bottom) = 1MΩ
// Divider ratio: V_bat = V_adc × 1470 / 1000 = V_adc × 1.47
static const battery_charge_percent_config_t kTestConfig = {
    .chemistry = BATTERY_CHEM_LIION,
    .adc_max_mv = 3300,
    .divider_r1_kohm = 470,
    .divider_r2_kohm = 1000,
    .voltage_min_mv = 3000,
    .voltage_max_mv = 4200,
    .custom_curve = NULL,
    .custom_curve_len = 0,
};

static int tests_passed = 0;
static int tests_failed = 0;

#define RUN_TEST(fn) do { \
    printf("  Running %s... ", #fn); \
    fn(); \
    printf("PASS\n"); \
    tests_passed++; \
  } while (0)

static void test_voltage_from_adc() {
  // With a 470k/1M divider, battery voltage = adc * (470+1000)/1000
  // adc = 2000 mV → bat = 2000 * 1470 / 1000 = 2940 mV
  uint16_t bat = battery_mv_from_adc_mv(&kTestConfig, 2000);
  assert(bat == 2940);

  // adc = 0 → bat = 0
  bat = battery_mv_from_adc_mv(&kTestConfig, 0);
  assert(bat == 0);

  // adc = 2857 mV → bat ≈ 4200 mV (full charge)
  bat = battery_mv_from_adc_mv(&kTestConfig, 2857);
  assert(bat >= 4197 && bat <= 4202);
}

static void test_percent_full_charge() {
  // Battery at 4.2V → adc = 4200 * 1000 / 1470 ≈ 2857 mV
  uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, 2857);
  assert(pct >= 95 && pct <= 100);
}

static void test_percent_empty() {
  // Battery at 3.0V → adc = 3000 * 1000 / 1470 ≈ 2041 mV
  uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, 2041);
  assert(pct <= 5);
}

static void test_percent_mid_range() {
  // Battery at 3.7V → adc = 3700 * 1000 / 1470 ≈ 2517 mV
  uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, 2517);
  assert(pct >= 30 && pct <= 50);
}

static void test_below_min_voltage() {
  // Battery below minimum → 0%
  // 2.5V → adc = 2500 * 1000 / 1470 ≈ 1701 mV
  uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, 1701);
  assert(pct == 0);
}

static void test_above_max_voltage() {
  // Battery above maximum → 100%
  // 4.5V → adc = 4500 * 1000 / 1470 ≈ 3061 mV
  uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, 3061);
  assert(pct == 100);
}

static void test_null_config() {
  uint8_t pct = battery_charge_percent_from_adc_mv(NULL, 1000);
  assert(pct == 0);

  uint16_t mv = battery_mv_from_adc_mv(NULL, 1000);
  assert(mv == 0);
}

static void test_zero_divider() {
  battery_charge_percent_config_t bad = kTestConfig;
  bad.divider_r2_kohm = 0;
  uint16_t mv = battery_mv_from_adc_mv(&bad, 1000);
  assert(mv == 0);
}

static void test_monotonic_increase() {
  // Percent should never decrease as ADC voltage increases.
  uint8_t prev = 0;
  for (uint16_t adc = 0; adc <= 3300; adc += 10) {
    uint8_t pct = battery_charge_percent_from_adc_mv(&kTestConfig, adc);
    assert(pct >= prev);
    prev = pct;
  }
}

static void test_custom_curve() {
  static const battery_curve_point_t curve[] = {
      {3000, 0},
      {3300, 10},
      {3600, 40},
      {3900, 80},
      {4200, 100},
  };

  battery_charge_percent_config_t cfg = {
      .chemistry = BATTERY_CHEM_CUSTOM,
      .adc_max_mv = 3300,
      .divider_r1_kohm = 0,
      .divider_r2_kohm = 1000,  // No divider: V_bat = V_adc
      .voltage_min_mv = 3000,
      .voltage_max_mv = 4200,
      .custom_curve = curve,
      .custom_curve_len = 5,
  };

  // At 3000mV → 0%
  uint8_t pct = battery_charge_percent_from_adc_mv(&cfg, 3000);
  assert(pct == 0);

  // At 4200mV → 100%
  pct = battery_charge_percent_from_adc_mv(&cfg, 4200);
  assert(pct == 100);

  // At 3600mV → 40%
  pct = battery_charge_percent_from_adc_mv(&cfg, 3600);
  assert(pct == 40);

  // Between 3300 and 3600 → interpolated between 10 and 40
  pct = battery_charge_percent_from_adc_mv(&cfg, 3450);
  assert(pct >= 20 && pct <= 30);
}

int main() {
  printf("=== battery_charge_percent tests ===\n");
  RUN_TEST(test_voltage_from_adc);
  RUN_TEST(test_percent_full_charge);
  RUN_TEST(test_percent_empty);
  RUN_TEST(test_percent_mid_range);
  RUN_TEST(test_below_min_voltage);
  RUN_TEST(test_above_max_voltage);
  RUN_TEST(test_null_config);
  RUN_TEST(test_zero_divider);
  RUN_TEST(test_monotonic_increase);
  RUN_TEST(test_custom_curve);
  printf("\n%d passed, %d failed\n", tests_passed, tests_failed);
  return tests_failed;
}
