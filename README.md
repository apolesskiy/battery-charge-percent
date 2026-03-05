# battery_charge_percent

Estimate battery charge percentage from ADC voltage readings through a resistor divider.

## Features

- Convert ADC millivolt readings to battery voltage accounting for resistor divider ratio
- Estimate charge percentage using piecewise-linear discharge curves
- Built-in 1S Li-Ion discharge curve
- Support for user-provided custom voltage curves (any chemistry)

## Installation

### ESP-IDF Component Manager

Add to your project's `idf_component.yml`:

```yaml
dependencies:
  apolesskiy/battery-charge-percent:
    git: https://github.com/apolesskiy/battery-charge-percent.git
```

### Manual

Copy the component directory into your project's `components/` folder.

## Usage

```c
#include "battery_charge_percent.h"

// Configure for your hardware
battery_charge_percent_config_t config = {
    .chemistry = BATTERY_CHEM_LIION,
    .adc_max_mv = 3300,
    .divider_r1_kohm = 470,   // Top resistor (VBAT to ADC pin)
    .divider_r2_kohm = 1000,  // Bottom resistor (ADC pin to GND)
    .voltage_min_mv = 3000,
    .voltage_max_mv = 4200,
};

// Read ADC and convert
uint16_t adc_mv = /* your ADC reading in mV */;
uint16_t battery_mv = battery_mv_from_adc_mv(&config, adc_mv);
uint8_t percent = battery_charge_percent_from_adc_mv(&config, adc_mv);
```

### Custom Voltage Curve

```c
// Define your own discharge curve
static const battery_curve_point_t my_curve[] = {
    {2500, 0},
    {2800, 10},
    {3000, 30},
    {3200, 60},
    {3300, 90},
    {3400, 100},
};

battery_charge_percent_config_t config = {
    .chemistry = BATTERY_CHEM_CUSTOM,
    .adc_max_mv = 3300,
    .divider_r1_kohm = 470,
    .divider_r2_kohm = 1000,
    .voltage_min_mv = 2500,
    .voltage_max_mv = 3400,
    .custom_curve = my_curve,
    .custom_curve_len = sizeof(my_curve) / sizeof(my_curve[0]),
};

uint8_t percent = battery_charge_percent_from_adc_mv(&config, adc_mv);
```

## Voltage Divider

Expected circuit:

```
VBAT ---[ R1 ]--- ADC_PIN ---[ R2 ]--- GND
         (top)               (bottom)
```

- `V_adc = V_bat × R2 / (R1 + R2)`
- `V_bat = V_adc × (R1 + R2) / R2`

## License

MIT
