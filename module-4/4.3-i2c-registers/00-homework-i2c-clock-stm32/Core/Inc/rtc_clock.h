#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H

#include <stdint.h>
#include "stm32f4xx_hal.h"   // I2C_HandleTypeDef

// One reading of the DS1307, passed from the reader to the display
typedef struct {
  uint8_t hour;    // 0-23
  uint8_t min;     // 0-59
  uint8_t sec;     // 0-59
  uint8_t dow;     // day of week 1-7, 1 = Monday: the DS1307 only counts it, the meaning is ours
  uint8_t date;    // day of month 1-31
  uint8_t month;   // 1-12
  uint16_t year;   // 2000-2099
} clock_time_t;

void rtc_clock_init(I2C_HandleTypeDef *hi2c);
void rtc_clock_read(clock_time_t *t);
void rtc_clock_set(const clock_time_t *t);

#endif // RTC_CLOCK_H
