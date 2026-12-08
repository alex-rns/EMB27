#pragma once

#include <stdbool.h>

// The KY-040 push button (SW), polled: no interrupt.
void button_init(void);
bool button_pressed(void); // true once per press; call it every loop, see button.c
