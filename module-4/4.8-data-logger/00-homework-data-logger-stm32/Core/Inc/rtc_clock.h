#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H

#include <stdint.h>
#include "stm32f4xx_hal.h"  // I2C_HandleTypeDef

// One reading of the DS1307: shown on the screen now, sent to the ESP32 later
typedef struct {
    uint16_t year;   // 2000-2099
    uint8_t month;   // 1-12
    uint8_t day;     // day of the month, 1-31
    uint8_t hour;    // 0-23
    uint8_t minute;  // 0-59
    uint8_t second;  // 0-59
} rtc_time_t;

void rtc_clock_init(I2C_HandleTypeDef *hi2c);
void rtc_clock_read(rtc_time_t *t);
void rtc_clock_set(const rtc_time_t *t);

#endif
