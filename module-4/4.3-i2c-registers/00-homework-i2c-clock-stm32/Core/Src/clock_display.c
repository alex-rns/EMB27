#include <stdio.h>   // snprintf
#include "clock_display.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// One buffer for both lines, sized as the compiler counts the longer one (a uint8_t up to 3 digits, a uint16_t up
// to 5): "Sat 255.255.65535" = 17 + 1. The real texts are "15:33:59" (8) and "Sat 14.02.2026" (14)
#define TEXT_SIZE 18
#define TIME_X 8    // px from the left edge
#define TIME_Y 8    // px from the top edge; Font_11x18 is 18 px tall
#define DATE_X 8
#define DATE_Y 34   // under the time with an 8 px gap
#define BAR_Y_TOP 58      // the seconds bar: the bottom 6 rows, under the date (Font_7x10 ends at row 43)
#define BAR_Y_BOTTOM 63
#define SEC_PER_MIN 60

// Index = clock_time_t.dow (1 = Monday); 0 stands for a value outside 1-7
static const char *const DOW_NAMES[] = { "---", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };

void clock_display_init(void)
{
  ssd1306_Init();   // ends by sending an all-black screen
}

void clock_display_show(const clock_time_t *t)
{
  char text[TEXT_SIZE];

  snprintf(text, sizeof text, "%02d:%02d:%02d", t->hour, t->min, t->sec);
  ssd1306_SetCursor(TIME_X, TIME_Y);
  ssd1306_WriteString(text, Font_11x18, White);   // draws into the RAM buffer only

  uint8_t dow = (t->dow <= 7) ? t->dow : 0;        // a garbage register must not index past the table
  snprintf(text, sizeof text, "%.3s %02d.%02d.%04d", DOW_NAMES[dow], t->date, t->month, t->year);
  ssd1306_SetCursor(DATE_X, DATE_Y);
  ssd1306_WriteString(text, Font_7x10, White);

  // Seconds bar: grows across the screen during each minute, 0 px at :00, 125 px at :59
  uint8_t bar_w = (uint8_t)(t->sec * SSD1306_WIDTH / SEC_PER_MIN);
  ssd1306_FillRectangle(0, BAR_Y_TOP, SSD1306_WIDTH - 1, BAR_Y_BOTTOM, Black);   // wipe the previous bar
  if (bar_w > 0) {   // bar_w - 1 would wrap to 255 and fill the whole row
    ssd1306_FillRectangle(0, BAR_Y_TOP, bar_w - 1, BAR_Y_BOTTOM, White);
  }

  ssd1306_UpdateScreen();                         // sends the whole buffer: ~100 ms at 100 kHz
}
