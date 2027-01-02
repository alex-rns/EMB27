#ifndef APP_H
#define APP_H

#include "stm32f4xx_hal.h"  // I2C_HandleTypeDef

void app_init(I2C_HandleTypeDef *hi2c, UART_HandleTypeDef *huart);  // once, after CubeMX has set up the clock and the pins
void app_loop(void);                     // over and over, from main()'s while (1)

#endif
