#pragma once

// A KY-040 rotary encoder on one PCNT unit: X4 decoding (4 counts per click) behind a glitch filter.
void encoder_init(void);
int encoder_clicks(void); // whole clicks since the start, clockwise is positive
