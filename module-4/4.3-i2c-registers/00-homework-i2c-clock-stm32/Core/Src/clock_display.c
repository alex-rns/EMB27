#include <stdio.h>   // snprintf
#include "clock_display.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

// "HH:MM:SS" needs 9 bytes, but the compiler sizes the text for any uint8_t (up to 3 digits each): 3 * 3 + 2 + 1
#define TIME_TEXT_SIZE 12
#define TIME_X 8   // px from the left edge
#define TIME_Y 8   // px from the top edge

void clock_display_init(void)
{
  ssd1306_Init();   // ends by sending an all-black screen
}

void clock_display_show(const clock_time_t *t)
{
  char text[TIME_TEXT_SIZE];
  snprintf(text, sizeof text, "%02d:%02d:%02d", t->hour, t->min, t->sec);

  ssd1306_SetCursor(TIME_X, TIME_Y);
  ssd1306_WriteString(text, Font_11x18, White);   // draws into the RAM buffer only
  ssd1306_UpdateScreen();                          // sends the whole buffer: ~100 ms at 100 kHz
}
