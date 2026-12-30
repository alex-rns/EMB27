#include <stddef.h>  // NULL
#include "app.h"
#include "display.h"
#include "rtc_clock.h"
#include "weather_sensor.h"

// 1 writes RTC_SET_TIME into the DS1307 at start-up. Flash once with 1 and a time a little ahead, then again with 0:
// the DS1307 keeps counting on its battery, and with 1 every reset would rewind it
#define RTC_SET_ON_BOOT 0
#define RTC_SET_TIME { .year = 2026, .month = 12, .day = 30, .hour = 14, .minute = 47, .second = 31 }

void app_init(I2C_HandleTypeDef *hi2c)
{
    display_init();
    rtc_clock_init(hi2c);
#if RTC_SET_ON_BOOT
    const rtc_time_t set_time = RTC_SET_TIME;
    rtc_clock_set(&set_time);
#endif
    weather_sensor_init(hi2c);
}

void app_loop(void)
{
    rtc_time_t now;
    weather_t weather;

    rtc_clock_read(&now);
    bool weather_ok = weather_sensor_read(&weather);
    // One frame takes about 100 ms (the screen transfer), so the loop runs ~10 times a second
    display_show(&now, weather_ok ? &weather : NULL);
}
