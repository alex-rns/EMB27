#include <stdio.h>   // snprintf
#include <stdlib.h>  // abs
#include <string.h>  // strlen
#include "display.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// One buffer for every text, with room to spare: GCC's -Wformat-truncation counts each number at its type's widest
#define TEXT_SIZE 32
// The layout, top to bottom on the 64 rows
// "HH:MM" in Font_16x26 (5 * 16 = 80 px), a 4 px gap, "SS" in Font_11x18 (2 * 11 = 22 px): 106 px, centred
#define HHMM_X 11
#define HHMM_Y 0
#define SS_X 95  // HHMM_X + 80 + 4
#define SS_Y 6   // digit bottoms aligned: a Font_16x26 digit ends at row 20 of its cell, a Font_11x18 one at row 14
#define DATE_Y 29     // Font_7x10, 3 rows under the big font's cell (rows 0-25)
#define WEATHER_Y 42  // 3 rows under the date (rows 29-38)
#define STATUS_Y 54   // Font_7x10 on the bottom 10 rows, 4 rows under the weather (rows 42-49)

static const char *const STATUS_TEXT[] = {
    [STATUS_EEPROM_ERROR] = "EEPROM error",
    [STATUS_SENSOR_ERROR] = "BME280 error",
    [STATUS_NO_CREDS] = "No Wi-Fi creds",
    [STATUS_INIT] = "Init",
};

void display_init(void)
{
    ssd1306_Init();  // the OLED's start-up commands over I2C1 (hi2c1 is set in ssd1306_conf.h)
}

static void draw_centered(uint8_t y, const char *text, SSD1306_Font_t font)
{
    ssd1306_SetCursor((uint8_t)((SSD1306_WIDTH - strlen(text) * font.width) / 2), y);
    ssd1306_WriteString((char *)text, font, White);  // the library takes a non-const string but only reads it
}

void display_show(const rtc_time_t *t, const weather_t *w, system_status_t status)
{
    char text[TEXT_SIZE];

    ssd1306_Fill(Black);  // clears the 1024-byte copy of the screen in RAM; nothing is sent yet

    snprintf(text, sizeof text, "%02d:%02d", t->hour, t->minute);
    ssd1306_SetCursor(HHMM_X, HHMM_Y);
    ssd1306_WriteString(text, Font_16x26, White);
    snprintf(text, sizeof text, "%02d", t->second);
    ssd1306_SetCursor(SS_X, SS_Y);
    ssd1306_WriteString(text, Font_11x18, White);

    snprintf(text, sizeof text, "%02d.%02d.%04d", t->day, t->month, t->year);
    draw_centered(DATE_Y, text, Font_7x10);

    if (w != NULL) {
        int tenths = w->temp_tenths;
        // Whole degrees and tenths apart (nano printf has no %f), the sign apart too, so -0.5 doesn't print as "0.-5".
        // Font_6x8: the widest text over the sensor's range, "-40.0C 100% 1100hPa", is 19 * 6 = 114 px (7x10: 133)
        snprintf(text, sizeof text, "%s%d.%dC %d%% %dhPa", tenths < 0 ? "-" : "", abs(tenths) / 10, abs(tenths) % 10,
                 w->humidity_pct, w->pressure_hpa);
        draw_centered(WEATHER_Y, text, Font_6x8);
    } else {
        draw_centered(WEATHER_Y, "--", Font_6x8);  // the status line says why
    }

    draw_centered(STATUS_Y, STATUS_TEXT[status], Font_7x10);

    ssd1306_UpdateScreen();  // sends the whole buffer to the OLED (about 100 ms at 100 kHz)
}
