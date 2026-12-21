#ifndef APP_H
#define APP_H

#include "main.h"   // SPI_HandleTypeDef

void app_init(SPI_HandleTypeDef *hspi);
void app_loop(void);

#endif // APP_H
