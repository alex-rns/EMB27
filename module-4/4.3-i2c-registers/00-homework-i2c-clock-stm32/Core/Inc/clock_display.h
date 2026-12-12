#ifndef CLOCK_DISPLAY_H
#define CLOCK_DISPLAY_H

#include "rtc_clock.h"        // clock_time_t
#include "weather_sensor.h"   // weather_t

void clock_display_init(void);
void clock_display_show(const clock_time_t *t, const weather_t *w);

#endif // CLOCK_DISPLAY_H
