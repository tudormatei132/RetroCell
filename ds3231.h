#pragma once
#include <stdint.h>

typedef struct {
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t date;
    uint8_t month;
    uint8_t year;   // 0-99
} ds3231_time_t;

void    ds3231_init(void);
uint8_t ds3231_read(ds3231_time_t *t);
uint8_t ds3231_write(const ds3231_time_t *t);
