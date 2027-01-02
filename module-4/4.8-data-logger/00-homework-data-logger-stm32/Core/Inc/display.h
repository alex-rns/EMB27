#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include "stm32f4xx_hal.h"    // I2C_HandleTypeDef
#include "rtc_clock.h"       // rtc_time_t
#include "status.h"          // system_status_t
#include "weather_sensor.h"  // weather_t

void display_init(I2C_HandleTypeDef *hi2c);
void display_boot_animation(void);  // blocks about 2 s: two eyes look around and blink
void display_show(const rtc_time_t *t, const weather_t *w, system_status_t status);  // w = NULL: no reading
bool display_busy(void);  // true while a frame is going out by DMA: I2C1 is taken

#endif
