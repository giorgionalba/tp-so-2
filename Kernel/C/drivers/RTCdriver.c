#include "../include/RTCdriver.h"

#define RTC_SECONDS   0x00
#define RTC_MINUTES   0x02
#define RTC_HOURS     0x04
#define RTC_DAY       0x07
#define RTC_MONTH     0x08
#define RTC_YEAR      0x09
#define RTC_CENTURY   0x32

#define ARGENTINA_UTC_OFFSET  -3

extern uint8_t asm_time_getData(int reg);

static uint8_t bcdToDecimal(uint8_t value) {
    return ((value >> 4) * 10) + (value & 0x0F);
}

static uint8_t readRtcDecimal(uint8_t reg) {
    return bcdToDecimal(asm_time_getData(reg));
}

uint8_t time_getSeconds() {
    return readRtcDecimal(RTC_SECONDS);
}

uint8_t time_getMinutes() {
    return readRtcDecimal(RTC_MINUTES);
}

uint8_t time_getHours() {
    return readRtcDecimal(RTC_HOURS);
}

uint8_t time_getDay() {
    return readRtcDecimal(RTC_DAY);
}

uint8_t time_getMonth() {
    return readRtcDecimal(RTC_MONTH);
}

uint16_t time_getYear() {
    uint16_t century = readRtcDecimal(RTC_CENTURY);
    uint16_t year = readRtcDecimal(RTC_YEAR);

    return century * 100 + year;
}

static int isLeapYear(int year) {
    return ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0);
}

static int daysInMonth(int month, int year) {
    static const int monthDays[12] = {
        31, 28, 31, 30,
        31, 30, 31, 31,
        30, 31, 30, 31
    };

    if (month == 2 && isLeapYear(year)) {
        return 29;
    }

    return monthDays[month - 1];
}

static void moveToPreviousDay(int *day, int *month, int *year) {
    (*day)--;

    if (*day > 0) {
        return;
    }

    (*month)--;

    if (*month <= 0) {
        *month = 12;
        (*year)--;
    }

    *day = daysInMonth(*month, *year);
}

void time_getTime(TimeStruct *ts) {
    if (!ts) {
        return;
    }

    int seconds = time_getSeconds();
    int minutes = time_getMinutes();
    int hours = time_getHours();
    int day = time_getDay();
    int month = time_getMonth();
    int year = time_getYear();

    hours += ARGENTINA_UTC_OFFSET;

    if (hours < 0) {
        hours += 24;
        moveToPreviousDay(&day, &month, &year);
    }

    ts->seconds = seconds;
    ts->minutes = minutes;
    ts->hours = hours;
    ts->day = day;
    ts->month = month;
    ts->year = year;
}
