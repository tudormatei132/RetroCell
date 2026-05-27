#pragma once
#include <stdint.h>
#include "display.h"

typedef enum { LOCKED = 0, UNLOCKED } MENU_STATE;

#define SMS_MAX 8   // max messages shown in inbox

typedef enum {
    SCREEN_HOME,
    SCREEN_CLOCK_VIEW,
    SCREEN_CLOCK_SET,
    SCREEN_MUSIC,
    SCREEN_SNAKE,
    SCREEN_SETTINGS,
    SCREEN_BRIGHTNESS,
    SCREEN_DIALER,
    SCREEN_SMS_LIST,
    SCREEN_SMS_READ,
} screen_t;

typedef struct main_menu_s {
    MENU_STATE state;
    screen_t   screen;
    uint8_t    home_cursor;          // 0=Clock,1=Music,2=Snake,3=Settings,4=Phone,5=SMS
    uint8_t    clock_field;          // 0-2=H/M/S  3-5=Day/Mo/Yr
    uint8_t    edit_h, edit_m, edit_s;
    uint8_t    edit_day, edit_mo, edit_yr;
    uint8_t    settings_cursor;
    uint8_t    inactive_limit;
    char       dial_buf[16];         // phone number (max 15 digits + null)
    uint8_t    dial_len;
    uint8_t    dial_calling;         // 1 = active call
    uint8_t    dial_error;           // 1 = module returned ERROR on ATD
    uint8_t    sms_indices[SMS_MAX]; // SIM slot indices of inbox messages
    uint8_t    sms_count;            // number of messages in inbox
    uint8_t    sms_cursor;           // selected message in list
    uint8_t    sms_loaded;           // 0 = list needs refresh from SIM
    uint8_t    sms_error;            // 1 = module/SIM error on last list fetch
    char       sms_sender[16];       // sender of currently viewed message
    char       sms_body[64];         // body of currently viewed message (truncated)
    void (*run)(struct main_menu_s*, display_driver_t*, uint32_t tick);
} main_menu_t;

void menu_init(main_menu_t *self, uint8_t inactive_limit);
void menu_run(main_menu_t *self, display_driver_t *display, uint32_t tick);
