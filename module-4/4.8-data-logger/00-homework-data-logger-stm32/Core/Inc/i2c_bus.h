#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "stm32f4xx_hal.h"

// Frees I2C1 if a device still holds SDA low (a reset in the middle of its byte), then sets I2C1 up again
void i2c_bus_clear(I2C_HandleTypeDef *hi2c);

#endif
