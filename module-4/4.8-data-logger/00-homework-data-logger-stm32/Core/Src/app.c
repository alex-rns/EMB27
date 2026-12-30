#include <stdio.h>   // snprintf
#include <stdlib.h>  // abs
#include "app.h"
#include "rtc_clock.h"
#include "weather_sensor.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// 1 writes RTC_SET_TIME into the DS1307 at start-up. Flash once with 1 and a time a little ahead, then again with 0:
// the DS1307 keeps counting on its battery, and with 1 every reset would rewind it
#define RTC_SET_ON_BOOT 0
#define RTC_SET_TIME { .year = 2026, .month = 12, .day = 30, .hour = 14, .minute = 47, .second = 31 }

#define ROW_HEIGHT 10  // Font_7x10 is 10 pixels high: 6 rows fit the 64-pixel screen

static void draw_row(uint8_t row, char *text)
{
    ssd1306_SetCursor(0, row * ROW_HEIGHT);  // x, y in pixels from the top-left corner
    ssd1306_WriteString(text, Font_7x10, White);
}

void app_init(I2C_HandleTypeDef *hi2c)
{
    ssd1306_Init();  // the OLED's start-up commands over I2C1 (hi2c1 is set in ssd1306_conf.h)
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
    char line[20];

    rtc_clock_read(&now);
    bool weather_ok = weather_sensor_read(&weather);

    ssd1306_Fill(Black);  // clears the 1024-byte copy of the screen in RAM; nothing is sent yet
    snprintf(line, sizeof line, "%04d-%02d-%02d", now.year, now.month, now.day);
    draw_row(0, line);
    snprintf(line, sizeof line, "%02d:%02d:%02d", now.hour, now.minute, now.second);
    draw_row(1, line);
    if (weather_ok) {
        int t = weather.temp_tenths;
        // Whole degrees and tenths apart (nano printf has no %f), the sign apart too, so -0.5 doesn't print as "0.-5"
        snprintf(line, sizeof line, "T %s%d.%d C", t < 0 ? "-" : "", abs(t) / 10, abs(t) % 10);
        draw_row(2, line);
        snprintf(line, sizeof line, "H %d %%", weather.humidity_pct);
        draw_row(3, line);
        snprintf(line, sizeof line, "P %d hPa", weather.pressure_hpa);
        draw_row(4, line);
    } else {
        draw_row(2, "BME280 error");
    }
    ssd1306_UpdateScreen();  // sends the whole buffer to the OLED (about 100 ms at 100 kHz), so the loop runs ~10 times a second
}
