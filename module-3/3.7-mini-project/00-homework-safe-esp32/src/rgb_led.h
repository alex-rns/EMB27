#pragma once

#include <stdint.h>

// A common-cathode RGB LED: each colour on its own GPIO, HIGH lights it.
// One resistor on the common leg limits every colour: fine while one colour lights at a time
// (two at once would share it, and the one with the lower forward voltage, red, would take most of the current).
// One value is one colour, so two can never light at once
typedef enum {
    RGB_OFF,
    RGB_RED,
    RGB_GREEN,
    RGB_BLUE,
} rgb_color_t;

void rgb_led_init(void);
void rgb_led_set(rgb_color_t color);         // a steady colour; stops an alarm
void rgb_led_alarm(uint32_t duration_ms);    // red and blue in turn for duration_ms, then off
void rgb_led_alarm_forever(void);            // the same until rgb_led_set() or a restart
void rgb_led_update(void);                   // call it every loop: it switches the alarm's colours
