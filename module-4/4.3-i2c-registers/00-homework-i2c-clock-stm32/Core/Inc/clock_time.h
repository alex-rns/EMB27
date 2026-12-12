#ifndef CLOCK_TIME_H
#define CLOCK_TIME_H

#include <stdint.h>

// One reading of the RTC, passed from the reader to the display
typedef struct {
  uint8_t hour;   // 0-23
  uint8_t min;    // 0-59
  uint8_t sec;    // 0-59
} clock_time_t;

#endif // CLOCK_TIME_H
