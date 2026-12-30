#ifndef APP_H
#define APP_H

void app_init(void);  // once, after CubeMX has set up the clock and the pins
void app_loop(void);  // over and over, from main()'s while (1)

#endif
