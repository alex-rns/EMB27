#pragma once

#include <stdbool.h>

// The safe's code entry: encoder clicks in, the code on the console.
void safe_start(void);
void safe_tick(int dir); // one encoder click: +1 clockwise, -1 counterclockwise
void safe_reset(void);   // the button: drop the digits entered so far; uses an attempt
bool safe_is_open(void); // the right code was entered; stays true until a restart
