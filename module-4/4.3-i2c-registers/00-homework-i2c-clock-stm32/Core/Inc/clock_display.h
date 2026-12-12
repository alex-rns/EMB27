#ifndef CLOCK_DISPLAY_H
#define CLOCK_DISPLAY_H

#include "clock_time.h"

void clock_display_init(void);
void clock_display_show(const clock_time_t *t);

#endif // CLOCK_DISPLAY_H
