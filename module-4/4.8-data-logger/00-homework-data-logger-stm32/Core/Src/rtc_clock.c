#include "rtc_clock.h"
#include "ds1307/ds1307.h"

void rtc_clock_init(I2C_HandleTypeDef *hi2c)
{
    DS1307_Init(hi2c);  // keeps the handle and clears the clock-halt bit, so the time runs
}

void rtc_clock_read(rtc_time_t *t)
{
    // Six separate transfers: if the second ticks between them, the fields can come from two different moments
    t->year = DS1307_GetYear();  // the century comes from the DS1307's RAM, written by DS1307_SetYear()
    t->month = DS1307_GetMonth();
    t->day = DS1307_GetDate();
    t->hour = DS1307_GetHour();  // 24 h mode: the library masks the 12/24 h bits away
    t->minute = DS1307_GetMinute();
    t->second = DS1307_GetSecond();
}

void rtc_clock_set(const rtc_time_t *t)
{
    DS1307_SetSecond(t->second);  // seconds first: a carry from the old seconds can't then bump the new minutes
    DS1307_SetMinute(t->minute);
    DS1307_SetHour(t->hour);      // writes 24 h mode
    DS1307_SetDate(t->day);
    DS1307_SetMonth(t->month);
    DS1307_SetYear(t->year);
}
