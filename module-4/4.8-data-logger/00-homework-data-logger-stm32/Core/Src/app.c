#include "app.h"
#include "ssd1306/ssd1306.h"
#include "ssd1306/ssd1306_fonts.h"

void app_init(void)
{
    ssd1306_Init();           // the OLED's start-up commands over I2C1 (hi2c1 is set in ssd1306_conf.h)
    ssd1306_Fill(Black);      // clears the 1024-byte copy of the screen in RAM; nothing is sent yet
    ssd1306_SetCursor(0, 0);  // top-left corner, in pixels
    ssd1306_WriteString("Data logger", Font_7x10, White);
    ssd1306_UpdateScreen();   // sends the whole buffer to the OLED (about 100 ms at 100 kHz)
}

void app_loop(void)
{
}
