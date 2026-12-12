#include "app.h"
#include "rtc_clock.h"
#include "clock_display.h"

// Pause between redraws. One pass = ~100 ms of UpdateScreen + this, so the screen refreshes ~5 times a second:
// a new second shows up at most ~200 ms late and none is skipped (the lecture's 1000 ms gave a 1.14 s pass)
#define LOOP_DELAY_MS 100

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
