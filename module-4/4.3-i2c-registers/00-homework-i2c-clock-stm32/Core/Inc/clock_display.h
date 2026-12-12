#ifndef CLOCK_DISPLAY_H
#define CLOCK_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "clock_time.h"

void clock_display_init(void);
// temp_ok false shows "--.- C" instead of temp_tenths (0.1 degC)
void clock_display_show(const clock_time_t *t, bool temp_ok, int16_t temp_tenths);

#endif // CLOCK_DISPLAY_H
