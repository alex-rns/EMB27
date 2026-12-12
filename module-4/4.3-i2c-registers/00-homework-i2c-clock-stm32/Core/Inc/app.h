#ifndef APP_H
#define APP_H

#include "stm32f4xx_hal.h"   // I2C_HandleTypeDef

void app_init(I2C_HandleTypeDef *hi2c);   // the bus of the DS1307 and the BME280 (the OLED library takes hi2c1 itself)
void app_loop(void);

#endif // APP_H
