#include "rtc_clock.h"
#include "ds1307/ds1307.h"

void rtc_clock_init(I2C_HandleTypeDef *hi2c)
{
  DS1307_Init(hi2c);   // keeps the handle and clears the clock-halt bit, so the time runs
}

void rtc_clock_read(clock_time_t *t)
{
  // Seven separate transfers: if the second ticks between them, the fields can come from two different times
  t->hour = DS1307_GetHour();     // 24 h mode only: the library masks the 12/24 h bits away
  t->min = DS1307_GetMinute();
  t->sec = DS1307_GetSecond();
  t->dow = DS1307_GetDayOfWeek();
  t->date = DS1307_GetDate();
  t->month = DS1307_GetMonth();
  t->year = DS1307_GetYear();     // century from the DS1307's RAM, written by rtc_clock_set()
}

void rtc_clock_set(const clock_time_t *t)
{
  DS1307_SetSecond(t->sec);   // seconds first: a carry from the old seconds can't then bump the new minutes
  DS1307_SetMinute(t->min);
  DS1307_SetHour(t->hour);    // writes 24 h mode
  DS1307_SetDayOfWeek(t->dow);
  DS1307_SetDate(t->date);
  DS1307_SetMonth(t->month);
  DS1307_SetYear(t->year);    // also keeps the century in the DS1307's RAM (0x10): GetYear reads it from there
}
