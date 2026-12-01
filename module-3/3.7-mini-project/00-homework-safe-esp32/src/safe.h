#pragma once

// The safe's code entry: encoder clicks in, the code on the console.

// What just happened, for the lock and the LED
typedef enum {
    SAFE_EVENT_NONE,
    SAFE_EVENT_OPENED,   // the right code was entered: the safe stays open until a restart
    SAFE_EVENT_WRONG,    // a wrong code was entered
} safe_event_t;

void safe_start(void);
void safe_tick(int dir); // one encoder click: +1 clockwise, -1 counterclockwise
void safe_reset(void);   // the button: drop the digits entered so far; uses an attempt
safe_event_t safe_take_event(void); // the last event, once; then SAFE_EVENT_NONE until the next one
