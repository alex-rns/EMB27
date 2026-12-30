#ifndef DISPLAY_H
#define DISPLAY_H

#include "rtc_clock.h"       // rtc_time_t
#include "weather_sensor.h"  // weather_t

void display_init(void);
void display_show(const rtc_time_t *t, const weather_t *w);  // w = NULL: the sensor didn't answer

#endif
