/**
 * @file basic_example.c
 * @brief Basic usage of battery_charge_percent with a Li-Ion battery.
 *
 * This example shows how to configure the component for a typical
 * 1S Li-Ion battery with a resistor divider on an ESP32 ADC pin.
 */

#include <stdio.h>
#include "battery_charge_percent.h"

void app_main(void) {
  // Configure for a 1S Li-Ion cell with voltage divider:
  //   VBAT --470k-- ADC_PIN --1M-- GND
  battery_charge_percent_config_t config = {
      .chemistry = BATTERY_CHEM_LIION,
      .adc_max_mv = 3300,
      .divider_r1_kohm = 470,
      .divider_r2_kohm = 1000,
      .voltage_min_mv = 3000,
      .voltage_max_mv = 4200,
      .custom_curve = NULL,
      .custom_curve_len = 0,
  };

  // Simulate some ADC readings
  uint16_t test_readings[] = {1500, 2000, 2500, 2800, 2857};

  for (int i = 0; i < 5; i++) {
    uint16_t adc_mv = test_readings[i];
    uint16_t bat_mv = battery_mv_from_adc_mv(&config, adc_mv);
    uint8_t percent = battery_charge_percent_from_adc_mv(&config, adc_mv);
    printf("ADC: %d mV -> Battery: %d mV -> Charge: %d%%\n",
           adc_mv, bat_mv, percent);
  }
}
