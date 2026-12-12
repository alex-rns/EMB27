#include "app.h"
#include "rtc_clock.h"
#include "weather_sensor.h"
#include "clock_display.h"

// Pause between redraws. One pass = ~100 ms of UpdateScreen + this, so the screen refreshes ~5 times a second:
// a new second shows up at most ~200 ms late and none is skipped (the lecture's 1000 ms gave a 1.14 s pass)
#define LOOP_DELAY_MS 100

// 1 writes RTC_SET_TIME into the DS1307 at boot. Flash once with 1 and the time a little ahead, then back with 0:
// the DS1307 keeps counting on its battery, and with 1 every reset would rewind it
#define RTC_SET_ON_BOOT 0
#define RTC_SET_TIME { .hour = 12, .min = 58, .sec = 0, .dow = 6, .date = 12, .month = 12, .year = 2026 }

void app_init(I2C_HandleTypeDef *hi2c)
{
  clock_display_init();
  rtc_clock_init(hi2c);
#if RTC_SET_ON_BOOT
  const clock_time_t set_time = RTC_SET_TIME;
  rtc_clock_set(&set_time);
#endif
  weather_sensor_init(hi2c);   // no sensor: the screen shows dashes
}

void app_loop(void)
{
  clock_time_t now;
  weather_t weather = { 0 };

  rtc_clock_read(&now);
  bool weather_ok = weather_sensor_read(&weather);
  clock_display_show(&now, weather_ok, &weather);
  HAL_Delay(LOOP_DELAY_MS);
}
