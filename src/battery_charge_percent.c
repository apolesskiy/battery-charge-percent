/*
 * SPDX-FileCopyrightText: 2026 Alexander Polesskiy
 * SPDX-License-Identifier: MIT
 */

#include "battery_charge_percent.h"

#include <stddef.h>

/// Piecewise-linear LiIon discharge curve (typical 3.7V cell).
/// Points are ordered from lowest to highest voltage.
static const battery_curve_point_t kLiionCurve[] = {
    {3000, 0},
    {3300, 5},
    {3500, 10},
    {3600, 20},
    {3700, 40},
    {3800, 70},
    {3900, 85},
    {4100, 95},
    {4200, 100},
};

static const size_t kLiionCurveLen =
    sizeof(kLiionCurve) / sizeof(kLiionCurve[0]);

uint16_t battery_mv_from_adc_mv(
    const battery_charge_percent_config_t* config, uint16_t adc_mv) {
  if (config == NULL || config->divider_r2_kohm == 0) {
    return 0;
  }
  uint32_t total = (uint32_t)config->divider_r1_kohm +
                   (uint32_t)config->divider_r2_kohm;
  uint32_t bat_mv = ((uint32_t)adc_mv * total) / config->divider_r2_kohm;
  return (uint16_t)bat_mv;
}

/**
 * @brief Interpolate a percentage from a discharge curve.
 *
 * @param curve Array of curve points sorted by ascending voltage_mv.
 * @param len Number of points in the curve.
 * @param voltage_mv Battery voltage in millivolts.
 * @return Interpolated charge percentage (0-100).
 */
static uint8_t lookup_percent(const battery_curve_point_t* curve, size_t len,
                              uint16_t voltage_mv) {
  if (len == 0) {
    return 0;
  }
  if (voltage_mv <= curve[0].voltage_mv) {
    return curve[0].percent;
  }
  if (voltage_mv >= curve[len - 1].voltage_mv) {
    return curve[len - 1].percent;
  }
  for (size_t i = 1; i < len; i++) {
    if (voltage_mv <= curve[i].voltage_mv) {
      uint32_t v_range = curve[i].voltage_mv - curve[i - 1].voltage_mv;
      uint32_t p_range = curve[i].percent - curve[i - 1].percent;
      uint32_t v_offset = voltage_mv - curve[i - 1].voltage_mv;
      uint32_t interpolated = curve[i - 1].percent +
                              (v_offset * p_range) / v_range;
      return (uint8_t)interpolated;
    }
  }
  return curve[len - 1].percent;
}

uint8_t battery_charge_percent_from_adc_mv(
    const battery_charge_percent_config_t* config, uint16_t adc_mv) {
  if (config == NULL) {
    return 0;
  }
  uint16_t bat_mv = battery_mv_from_adc_mv(config, adc_mv);

  if (bat_mv < config->voltage_min_mv) {
    return 0;
  }
  if (bat_mv > config->voltage_max_mv) {
    return 100;
  }

  const battery_curve_point_t* curve = NULL;
  size_t curve_len = 0;

  switch (config->chemistry) {
    case BATTERY_CHEM_CUSTOM:
      curve = config->custom_curve;
      curve_len = config->custom_curve_len;
      break;
    case BATTERY_CHEM_LIION:
    default:
      curve = kLiionCurve;
      curve_len = kLiionCurveLen;
      break;
  }

  if (curve == NULL || curve_len == 0) {
    return 0;
  }

  return lookup_percent(curve, curve_len, bat_mv);
}
