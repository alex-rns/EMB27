#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H

#include "stm32f4xx_hal.h"   // I2C_HandleTypeDef
#include "clock_time.h"

void rtc_clock_init(I2C_HandleTypeDef *hi2c);
void rtc_clock_read(clock_time_t *t);
void rtc_clock_set(const clock_time_t *t);

#endif // RTC_CLOCK_H
