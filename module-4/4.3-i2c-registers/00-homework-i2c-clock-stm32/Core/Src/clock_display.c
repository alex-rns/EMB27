#include <stdio.h>   // snprintf
#include "clock_display.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// One buffer for every text, with room to spare: GCC's -Wformat-truncation counts each number at its type's widest
#define TEXT_SIZE 32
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

static const char *const DOW_NAMES[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };   // dow 1 = Monday

void clock_display_init(void)
{
  ssd1306_Init();   // ends by sending an all-black screen
}

void clock_display_show(const clock_time_t *t, const weather_t *w)
{
  char text[TEXT_SIZE];

  ssd1306_Fill(Black);   // each frame starts from a black buffer, so nothing of the last one stays

  snprintf(text, sizeof text, "%02d:%02d", t->hour, t->min);
  ssd1306_SetCursor(HHMM_X, HHMM_Y);
  ssd1306_WriteString(text, Font_16x26, White);   // draws into the RAM buffer only

  snprintf(text, sizeof text, "%02d", t->sec);
  ssd1306_SetCursor(SS_X, SS_Y);
  ssd1306_WriteString(text, Font_11x18, White);

  snprintf(text, sizeof text, "%s %02d.%02d.%04d", DOW_NAMES[t->dow - 1], t->date, t->month, t->year);
  ssd1306_SetCursor(DATE_X, DATE_Y);
  ssd1306_WriteString(text, Font_7x10, White);

  snprintf(text, sizeof text, "%d.%dC %d%% %dhPa", w->temp_tenths / 10, w->temp_tenths % 10, w->humidity_pct,
           w->pressure_hpa);
  ssd1306_SetCursor(WEATHER_X, WEATHER_Y);
  ssd1306_WriteString(text, Font_7x10, White);

  // Seconds bar: grows across the screen during each minute, 1 px wide at :00, 126 px at :59
  ssd1306_FillRectangle(0, BAR_Y_TOP, t->sec * SSD1306_WIDTH / SEC_PER_MIN, BAR_Y_BOTTOM, White);

  ssd1306_UpdateScreen();   // sends the whole buffer: ~100 ms at 100 kHz
}
