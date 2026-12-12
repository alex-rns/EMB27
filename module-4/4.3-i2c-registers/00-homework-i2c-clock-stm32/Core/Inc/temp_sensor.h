#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"   // I2C_HandleTypeDef

void temp_sensor_init(I2C_HandleTypeDef *hi2c);
// 0.1 degC steps (235 = 23.5 degC); the sensor itself is accurate to +-0.5 degC (datasheet p. 12).
// false: no sensor or the read failed, *tenths_c left as it was
bool temp_sensor_read(int16_t *tenths_c);

#endif // TEMP_SENSOR_H
