#pragma once

// The safe's code entry: encoder clicks in, the code on the console.
void safe_start(void);
void safe_tick(int dir); // one encoder click: +1 clockwise, -1 counterclockwise
