#ifndef APP_H
#define APP_H

#include "main.h"   // ADC_HandleTypeDef, UART_HandleTypeDef

void app_init(ADC_HandleTypeDef *hadc, UART_HandleTypeDef *huart);
void app_loop(void);

#endif // APP_H
