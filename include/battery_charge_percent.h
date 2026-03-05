#pragma once

/**
 * @file battery_charge_percent.h
 * @brief Convert ADC readings from a resistor-divider battery monitor
 *        into battery voltage (mV) and charge percentage (0-100).
 *
 * Expected voltage divider circuit:
 *
 *     VBAT ---[ R1 ]--- ADC_PIN ---[ R2 ]--- GND
 *              (top)               (bottom)
 *
 * V_adc = V_bat × R2 / (R1 + R2)
 * V_bat = V_adc × (R1 + R2) / R2
 *
 * Example: VBAT --470k-- ADC --1M-- GND
 *   R1 (top)    = 470 kΩ
 *   R2 (bottom) = 1000 kΩ
 *   Ratio = 1470/1000 = 1.47
 *   At V_bat=4.2V → V_adc ≈ 2857 mV
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A single point on a voltage-to-percent discharge curve.
 *
 * Points must be ordered from lowest to highest voltage_mv.
 */
typedef struct {
  uint16_t voltage_mv;
  uint8_t percent;
} battery_curve_point_t;

/**
 * @brief Battery chemistry selection.
 */
typedef enum {
  BATTERY_CHEM_LIION = 0,  /**< Built-in 1S Li-Ion curve. */
  BATTERY_CHEM_CUSTOM,      /**< User-provided curve via custom_curve. */
} battery_chemistry_t;

/**
 * @brief Configuration for battery charge percentage estimation.
 */
typedef struct {
  battery_chemistry_t chemistry;
  uint16_t adc_max_mv;         /**< ADC full-scale voltage in mV. */
  uint16_t divider_r1_kohm;    /**< Top resistor (VBAT to ADC pin) in kΩ. */
  uint16_t divider_r2_kohm;    /**< Bottom resistor (ADC pin to GND) in kΩ. */
  uint16_t voltage_min_mv;     /**< Battery empty voltage in mV. */
  uint16_t voltage_max_mv;     /**< Battery full voltage in mV. */
  const battery_curve_point_t* custom_curve;  /**< User-provided curve (NULL for built-in). */
  size_t custom_curve_len;     /**< Number of points in custom_curve. */
} battery_charge_percent_config_t;

/**
 * @brief Convert an ADC reading in millivolts to a battery charge percentage.
 *
 * @param config Pointer to configuration struct.
 * @param adc_mv ADC reading in millivolts.
 * @return Charge percentage (0-100).
 */
uint8_t battery_charge_percent_from_adc_mv(
    const battery_charge_percent_config_t* config, uint16_t adc_mv);

/**
 * @brief Convert an ADC reading in millivolts to the actual battery voltage.
 *
 * Formula: bat_mv = adc_mv × (R1 + R2) / R2
 *
 * @param config Pointer to configuration struct.
 * @param adc_mv ADC reading in millivolts.
 * @return Battery voltage in millivolts.
 */
uint16_t battery_mv_from_adc_mv(
    const battery_charge_percent_config_t* config, uint16_t adc_mv);

#ifdef __cplusplus
}
#endif
