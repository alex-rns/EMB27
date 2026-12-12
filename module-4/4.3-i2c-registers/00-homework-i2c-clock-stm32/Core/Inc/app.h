#ifndef APP_H
#define APP_H

#include "stm32f4xx_hal.h"   // I2C_HandleTypeDef

void app_init(I2C_HandleTypeDef *hi2c);   // the bus the OLED and the DS1307 share
void app_loop(void);

#endif // APP_H
