#ifndef WEATHER_SENSOR_H
#define WEATHER_SENSOR_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"  // I2C_HandleTypeDef

// One BME280 reading, each value rounded to the sensor's accuracy (datasheet p. 9, 11, 12)
typedef struct {
    int16_t temp_tenths;    // 0.1 degC (235 = 23.5 degC): accurate to +-0.5 degC
    uint8_t humidity_pct;   // %RH, whole: accurate to +-3 %RH
    uint16_t pressure_hpa;  // hPa, whole: accurate to +-1.7 hPa; at the sensor, not reduced to sea level
} weather_t;

void weather_sensor_init(I2C_HandleTypeDef *hi2c);  // remembers whether the sensor answered
bool weather_sensor_read(weather_t *w);             // false: no answer at init or now, *w left as it was

#endif
