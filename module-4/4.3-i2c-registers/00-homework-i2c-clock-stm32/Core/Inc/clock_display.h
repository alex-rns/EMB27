#ifndef CLOCK_DISPLAY_H
#define CLOCK_DISPLAY_H

#include <stdbool.h>
#include "rtc_clock.h"        // clock_time_t
#include "weather_sensor.h"   // weather_t

void clock_display_init(void);
// weather_ok false shows dashes instead of *w
void clock_display_show(const clock_time_t *t, bool weather_ok, const weather_t *w);

#endif // CLOCK_DISPLAY_H
