#include "app.h"
#include "rtc_clock.h"
#include "clock_display.h"

// The lecture's pause, kept for now: with ~100 ms of UpdateScreen one pass takes ~1.14 s, so a second can be skipped
#define LOOP_DELAY_MS 1000

void app_init(I2C_HandleTypeDef *hi2c)
{
  clock_display_init();
  rtc_clock_init(hi2c);
}

void app_loop(void)
{
  clock_time_t now;
  rtc_clock_read(&now);
  clock_display_show(&now);
  HAL_Delay(LOOP_DELAY_MS);
}
