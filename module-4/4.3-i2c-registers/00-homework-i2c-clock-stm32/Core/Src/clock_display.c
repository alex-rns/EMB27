#include <stdio.h>   // snprintf
#include "clock_display.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// One buffer for every text, sized as the compiler counts the longest (a uint8_t up to 3 digits, a uint16_t up
// to 5): "-6553.9C 255% 65535hPa" = 22 + 1. The real texts are "15:33" (5), "59" (2), "Sat 14.02.2026" (14) and
// "23.4C 45% 1013hPa" (17)
#define TEXT_SIZE 23
// Top line: "HH:MM" in Font_16x26 (5 * 16 = 80 px), a 4 px gap, "SS" in Font_11x18 (2 * 11 = 22 px): 106 px, centred
#define HHMM_X 11
#define HHMM_Y 2
#define SS_X 95     // HHMM_X + 80 + 4
#define SS_Y 8      // digit bottoms aligned: a Font_16x26 digit ends at row 20 of its cell, a Font_11x18 one at row 14
// "Sat 14.02.2026" in Font_7x10 is 14 * 7 = 98 px wide, centred; 3 rows under the big font's cell (it ends at row 27)
#define DATE_X 15
#define DATE_Y 31
#define WEATHER_X 4       // "23.4C 45% 1013hPa" in Font_7x10 is 17 * 7 = 119 px: centred
#define WEATHER_Y 44      // 3 rows under the date
#define BAR_Y_TOP 58      // the seconds bar: the bottom 6 rows, under the weather line (it ends at row 53)
#define BAR_Y_BOTTOM 63
#define SEC_PER_MIN 60

// Index = clock_time_t.dow (1 = Monday); 0 stands for a value outside 1-7
static const char *const DOW_NAMES[] = { "---", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };

void clock_display_init(void)
{
  ssd1306_Init();   // ends by sending an all-black screen
}

void clock_display_show(const clock_time_t *t, bool weather_ok, const weather_t *w)
{
  char text[TEXT_SIZE];

  snprintf(text, sizeof text, "%02d:%02d", t->hour, t->min);
  ssd1306_SetCursor(HHMM_X, HHMM_Y);
  ssd1306_WriteString(text, Font_16x26, White);   // draws into the RAM buffer only

  snprintf(text, sizeof text, "%02d", t->sec);
  ssd1306_SetCursor(SS_X, SS_Y);
  ssd1306_WriteString(text, Font_11x18, White);

  uint8_t dow = (t->dow <= 7) ? t->dow : 0;        // a garbage register must not index past the table
  snprintf(text, sizeof text, "%.3s %02d.%02d.%04d", DOW_NAMES[dow], t->date, t->month, t->year);
  ssd1306_SetCursor(DATE_X, DATE_Y);
  ssd1306_WriteString(text, Font_7x10, White);

  if (weather_ok) {
    // The sign goes separately: -0.5 degC is -5 tenths, and -5 / 10 = 0 would lose it
    uint16_t abs_tenths = (uint16_t)((w->temp_tenths < 0) ? -w->temp_tenths : w->temp_tenths);
    snprintf(text, sizeof text, "%s%u.%uC %d%% %dhPa", (w->temp_tenths < 0) ? "-" : "", abs_tenths / 10u,
             abs_tenths % 10u, w->humidity_pct, w->pressure_hpa);
  } else {
    snprintf(text, sizeof text, "--.-C --%% ----hPa");
  }
  // The text's length changes ("9.9C" vs "23.4C", "999hPa"): wipe the line, or old pixels stay at its end
  ssd1306_FillRectangle(0, WEATHER_Y, SSD1306_WIDTH - 1, WEATHER_Y + Font_7x10.height - 1, Black);
  ssd1306_SetCursor(WEATHER_X, WEATHER_Y);
  ssd1306_WriteString(text, Font_7x10, White);

  // Seconds bar: grows across the screen during each minute, 0 px at :00, 125 px at :59
  uint8_t bar_w = (uint8_t)(t->sec * SSD1306_WIDTH / SEC_PER_MIN);
  ssd1306_FillRectangle(0, BAR_Y_TOP, SSD1306_WIDTH - 1, BAR_Y_BOTTOM, Black);   // wipe the previous bar
  if (bar_w > 0) {   // bar_w - 1 would wrap to 255 and fill the whole row
    ssd1306_FillRectangle(0, BAR_Y_TOP, bar_w - 1, BAR_Y_BOTTOM, White);
  }

  ssd1306_UpdateScreen();                          // sends the whole buffer: ~100 ms at 100 kHz
}
