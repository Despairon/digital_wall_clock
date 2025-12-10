#ifndef RTC_H
#define RTC_H

#ifdef __cplusplus
    extern "C"
    {
#endif

#include <stdint.h>
#include <stdbool.h>

#define RTC_TIME_UNAVAILABLE ((uint8_t)UINT8_MAX)
#define RTC_TEMP_UNAVAILABLE ((int8_t)INT8_MIN)
#define RTC_SECONDS_MAX (59U)
#define RTC_MINUTES_MAX (59U)
#define RTC_HOURS_MAX (23U)

bool rtc_init();
uint8_t rtc_get_seconds();
uint8_t rtc_get_minutes();
uint8_t rtc_get_hours();
int8_t rtc_get_temperature();
void rtc_set_seconds(uint8_t seconds);
void rtc_set_minutes(uint8_t minutes);
void rtc_set_hours(uint8_t hours);
void rtc_reg_cb_1s_tick(void(*const f)());
void rtc_interrupt();
void rtc_update();

#ifdef __cplusplus
    }
#endif

#endif