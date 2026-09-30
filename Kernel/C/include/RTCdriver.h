#ifndef RTC_DRIVER_H
#define RTC_DRIVER_H

#include <stdint.h>

typedef struct {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t day;
    uint8_t month;
    uint16_t year;
} TimeStruct;

uint8_t time_getSeconds(void);
uint8_t time_getMinutes(void);
uint8_t time_getHours(void);
uint8_t time_getDay(void);
uint8_t time_getMonth(void);
uint16_t time_getYear(void);

void time_getTime(TimeStruct *ts);

#endif
