#include "main_menu.h"
#include "keyboard.h"
#include "ds3231.h"
#include "snake.h"
#include "gsm.h"
#include <stdio.h>

#define DIAL_MAX     14   // 14 × 6 px = 84 px, fits exactly one display row
#define N_APPS        6
#define VISIBLE_APPS  4

static char digit_inc(char c, uint8_t is_first)
{
    if (c == '+') return '0';
    if (c == '9') return is_first ? '+' : '0';
    return (char)(c + 1);
}

static char digit_dec(char c, uint8_t is_first)
{
    if (c == '+') return '9';
    if (c == '0') return is_first ? '+' : '9';
    return (char)(c - 1);
}

extern button_t      button_event;
extern ds3231_time_t current_time;
extern uint8_t       music_playing;
extern uint8_t       brightness_adaptive;
extern uint8_t       brightness_manual;
extern uint8_t       incoming_call;

static void render_locked(display_driver_t *d)
{
    unsigned char buf[10];
    display_put_string(d, 12, 4,  (unsigned char *)"miniOS", 0);
    snprintf((char *)buf, sizeof(buf), "%02u:%02u",
             current_time.hours, current_time.minutes);
    display_put_string(d, 18, 18, buf, 0);
    snprintf((char *)buf, sizeof(buf), "%02u/%02u/%02u",
             current_time.date, current_time.month, current_time.year);
    display_put_string(d, 18, 28, buf, 0);
}

static void render_settings(main_menu_t *self, display_driver_t *d)
{
    static const char * const items[] = {"Brightness"};
    unsigned char buf[14];
    display_put_string(d, 0, 0, (unsigned char *)"Settings", 0);
    for (uint8_t i = 0; i < 1; i++) {
        snprintf((char *)buf, sizeof(buf), "%c %s",
                 i == self->settings_cursor ? '>' : ' ', items[i]);
        display_put_string(d, 0, 12 + i * 10, buf, 0);
    }
    display_put_string(d, 0, 40, (unsigned char *)"OK:Sel  <:Bk", 0);
}

static void render_brightness(display_driver_t *d)
{
    unsigned char buf[16];

    display_put_string(d, 0, 0, (unsigned char *)"Brightness", 0);

    snprintf((char *)buf, sizeof(buf), "OK:%s",
             brightness_adaptive ? "Adaptive" : "Manual");
    display_put_string(d, 0, 10, buf, 0);

    if (!brightness_adaptive) {
        for (uint8_t x = 0; x < 84; x++) {
            display_set_pixel(d, x, 22, 1);   // top
            display_set_pixel(d, x, 26, 1);   // bottom
        }
        display_set_pixel(d, 0,  23, 1);
        display_set_pixel(d, 0,  24, 1);
        display_set_pixel(d, 0,  25, 1);
        display_set_pixel(d, 83, 23, 1);
        display_set_pixel(d, 84, 24, 1);
        display_set_pixel(d, 83, 25, 1);
        uint8_t filled = 1 + (uint8_t)((uint16_t)brightness_manual * 82u / 255u);
        for (uint8_t x = 1; x <= filled; x++) {
            display_set_pixel(d, x, 23, 1);
            display_set_pixel(d, x, 24, 1);
            display_set_pixel(d, x, 25, 1);
        }
        snprintf((char *)buf, sizeof(buf), "%u%%",
                 (uint16_t)brightness_manual * 100u / 255u);
        display_put_string(d, 0, 30, buf, 0);
        display_put_string(d, 0, 40, (unsigned char *)"^v:+/-  <:Bk", 0);
    } else {
        display_put_string(d, 0, 40, (unsigned char *)"< Back", 0);
    }
}

static void render_home(main_menu_t *self, display_driver_t *d)
{
    static const char * const apps[N_APPS] = {"Clock","Music","Snake","Settings","Phone","SMS"};
    unsigned char buf[12];
    uint8_t scroll = (self->home_cursor >= VISIBLE_APPS)
                     ? self->home_cursor - VISIBLE_APPS + 1 : 0;
    display_put_string(d, 0, 0, (unsigned char *)"Apps", 0);
    for (uint8_t i = 0; i < VISIBLE_APPS; i++) {
        uint8_t idx = scroll + i;
        if (idx >= N_APPS) break;
        snprintf((char *)buf, sizeof(buf), "%c %s",
                 idx == self->home_cursor ? '>' : ' ', apps[idx]);
        display_put_string(d, 0, 10 + i * 10, buf, 0);
    }
}

static void render_clock_view(display_driver_t *d)
{
    unsigned char buf[12];
    display_put_string(d, 0, 0, (unsigned char *)"Clock", 0);
    snprintf((char *)buf, sizeof(buf), "%02u:%02u:%02u",
             current_time.hours, current_time.minutes, current_time.seconds);
    display_put_string(d, 0, 10, buf, 0);
    snprintf((char *)buf, sizeof(buf), "%02u/%02u/%02u",
             current_time.date, current_time.month, current_time.year);
    display_put_string(d, 0, 20, buf, 0);
    display_put_string(d, 0, 32, (unsigned char *)"OK:Set", 0);
    display_put_string(d, 0, 40, (unsigned char *)"< Back", 0);
}

static void render_clock_set(main_menu_t *self, display_driver_t *d)
{
    unsigned char buf[12];
    // BIG_FONT: 6px/char — HH@0, MM@18, SS@36 (same offsets for DD/MM/YY)
    static const uint8_t field_x[3] = {0, 18, 36};
    uint8_t fi = self->clock_field;

    display_put_string(d, 0, 0, (unsigned char *)"Set", 0);

    snprintf((char *)buf, sizeof(buf), "%02u:%02u:%02u",
             self->edit_h, self->edit_m, self->edit_s);
    display_put_string(d, 0, 8, buf, 0);
    if (fi < 3)
        display_put_string(d, field_x[fi], 16, (unsigned char *)"^^", 0);

    snprintf((char *)buf, sizeof(buf), "%02u/%02u/%02u",
             self->edit_day, self->edit_mo, self->edit_yr);
    display_put_string(d, 0, 24, buf, 0);
    if (fi >= 3)
        display_put_string(d, field_x[fi - 3], 32, (unsigned char *)"^^", 0);

    display_put_string(d, 0, 40, (unsigned char *)"< OK:Save", 0);
}

static void render_music(display_driver_t *d)
{
    display_put_string(d, 0, 0, (unsigned char *)"Music", 0);
    display_put_string(d, 0, 12,
                       music_playing
                           ? (unsigned char *)"Playing"
                           : (unsigned char *)"Paused", 0);
    display_put_string(d, 0, 30, (unsigned char *)"OK:Pause", 0);
    display_put_string(d, 0, 40, (unsigned char *)"< Back", 0);
}

static void render_dialer(main_menu_t *self, display_driver_t *d)
{
    display_put_string(d, 0, 0, (unsigned char *)"Phone", 0);

    if (self->dial_error) {
        display_put_string(d, 0, 12, (unsigned char *)self->dial_buf, 0);
        display_put_string(d, 0, 24, (unsigned char *)"GSM ERROR", 0);
        display_put_string(d, 0, 40, (unsigned char *)"OK:Retry <:Del", 0);
        return;
    }

    if (self->dial_calling) {
        display_put_string(d, 0, 12, (unsigned char *)self->dial_buf, 0);
        display_put_string(d, 0, 24, (unsigned char *)"Calling...", 0);
        display_put_string(d, 0, 40, (unsigned char *)"OK:Hangup", 0);
        return;
    }

    if (self->dial_len == 0) {
        display_put_string(d, 0, 14, (unsigned char *)"_", 0);
        display_put_string(d, 0, 32, (unsigned char *)">:add digit", 0);
        display_put_string(d, 0, 40, (unsigned char *)"<:Back", 0);
    } else {
        display_put_string(d, 0, 10, (unsigned char *)self->dial_buf, 0);
        display_put_string(d, (self->dial_len - 1) * 6, 18, (unsigned char *)"^", 0);
        display_put_string(d, 0, 30, (unsigned char *)"^v:dig >:add", 0);
        display_put_string(d, 0, 40, (unsigned char *)"OK:Call <:del", 0);
    }
}

static void render_incoming(display_driver_t *d)
{
    display_put_string(d, 6,  12, (unsigned char *)"Incoming call", 0);
    display_put_string(d, 6,  32, (unsigned char *)"Btn: Reject", 0);
}

static void render_sms_list(main_menu_t *self, display_driver_t *d)
{
    unsigned char buf[16];
    display_put_string(d, 0, 0, (unsigned char *)"SMS", 0);

    if (self->sms_error) {
        display_put_string(d, 0, 16, (unsigned char *)"GSM/SIM error", 0);
        display_put_string(d, 0, 40, (unsigned char *)"< Back", 0);
        return;
    }

    snprintf((char *)buf, sizeof(buf), "SMS (%u)", self->sms_count);
    display_put_string(d, 0, 0, buf, 0);

    if (self->sms_count == 0) {
        display_put_string(d, 0, 20, (unsigned char *)"No messages", 0);
        display_put_string(d, 0, 40, (unsigned char *)"< Back", 0);
        return;
    }

    for (uint8_t i = 0; i < self->sms_count && i < 3; i++) {
        snprintf((char *)buf, sizeof(buf), "%c Msg %u",
                 i == self->sms_cursor ? '>' : ' ', i + 1);
        display_put_string(d, 0, 10 + i * 10, buf, 0);
    }
    display_put_string(d, 0, 40, (unsigned char *)"OK:Read <:Bk", 0);
}

static void render_sms_read(main_menu_t *self, display_driver_t *d)
{
    unsigned char line[15];

    display_put_string(d, 0, 0, (unsigned char *)self->sms_sender, 0);

    for (uint8_t row = 0; row < 3; row++) {
        uint8_t off = row * 14;
        uint8_t len = 0;
        while (len < 14 && self->sms_body[off + len]) {
            line[len] = (unsigned char)self->sms_body[off + len];
            len++;
        }
        line[len] = '\0';
        if (len > 0)
            display_put_string(d, 0, 10 + row * 10, line, 0);
    }

    display_put_string(d, 0, 40, (unsigned char *)"< Del+Back", 0);
}

void menu_init(main_menu_t *self, uint8_t inactive_limit)
{
    self->state          = LOCKED;
    self->screen         = SCREEN_HOME;
    self->home_cursor    = 0;
    self->clock_field    = 0;
    self->edit_h         = 0;
    self->edit_m         = 0;
    self->edit_s         = 0;
    self->edit_day       = 1;
    self->edit_mo        = 1;
    self->edit_yr        = 0;
    self->settings_cursor = 0;
    self->inactive_limit = inactive_limit;
    self->dial_len        = 0;
    self->dial_calling    = 0;
    self->dial_error      = 0;
    self->dial_buf[0]     = '\0';
    self->sms_count       = 0;
    self->sms_cursor      = 0;
    self->sms_loaded      = 0;
    self->sms_error       = 0;
    self->sms_sender[0]   = '\0';
    self->sms_body[0]     = '\0';
    self->run            = menu_run;
}

void menu_run(main_menu_t *self, display_driver_t *display, uint32_t tick)
{
    static MENU_STATE prev_state = LOCKED;

    if (prev_state == LOCKED && self->state == UNLOCKED)
        self->screen = SCREEN_HOME;
    if (prev_state == UNLOCKED && self->state == LOCKED)
        music_playing = 0;

    prev_state = self->state;

    button_t ev   = button_event;
    button_event  = BUTTON_NONE;

    if (incoming_call) {
        self->state = UNLOCKED;  // keep screen on during incoming call
        if (ev != BUTTON_NONE) {
            gsm_hangup();
            incoming_call = 0;
            music_playing = 0;
        }
        render_incoming(display);
        return;
    }

    if (self->state == LOCKED) {
        if (ev != BUTTON_NONE)
            self->state = UNLOCKED;
        render_locked(display);
        return;
    }

    switch (self->screen) {

        case SCREEN_HOME:
            if      (ev == BUTTON_LEFT)                                      self->state = LOCKED;
            else if (ev == BUTTON_UP   && self->home_cursor > 0)             self->home_cursor--;
            else if (ev == BUTTON_DOWN && self->home_cursor < N_APPS - 1)    self->home_cursor++;
            else if (ev == BUTTON_OK) {
                if (self->home_cursor == 0) {
                    self->screen = SCREEN_CLOCK_VIEW;
                } else if (self->home_cursor == 1) {
                    music_playing = 1;
                    self->screen  = SCREEN_MUSIC;
                } else if (self->home_cursor == 2) {
                    snake_init(tick, tick >> 3);
                    self->screen = SCREEN_SNAKE;
                } else if (self->home_cursor == 3) {
                    self->settings_cursor = 0;
                    self->screen = SCREEN_SETTINGS;
                } else if (self->home_cursor == 4) {
                    self->dial_len     = 0;
                    self->dial_calling = 0;
                    self->dial_buf[0]  = '\0';
                    self->screen = SCREEN_DIALER;
                } else {
                    self->sms_loaded = 0;
                    self->sms_cursor = 0;
                    self->screen = SCREEN_SMS_LIST;
                }
            }
            render_home(self, display);
            break;

        case SCREEN_CLOCK_VIEW:
            if (ev == BUTTON_LEFT) {
                self->screen = SCREEN_HOME;
            } else if (ev == BUTTON_OK) {
                self->clock_field = 0;
                self->edit_h   = current_time.hours;
                self->edit_m   = current_time.minutes;
                self->edit_s   = current_time.seconds;
                self->edit_day = current_time.date;
                self->edit_mo  = current_time.month;
                self->edit_yr  = current_time.year;
                self->screen = SCREEN_CLOCK_SET;
            }
            render_clock_view(display);
            break;

        case SCREEN_CLOCK_SET: {
            uint8_t *fields[6]         = {&self->edit_h, &self->edit_m, &self->edit_s,
                                          &self->edit_day, &self->edit_mo, &self->edit_yr};
            static const uint8_t mx[6] = {23, 59, 59, 31, 12, 99};
            uint8_t fi                 = self->clock_field;

            if (ev == BUTTON_LEFT) {
                if (fi > 0) self->clock_field--;
                else        self->screen = SCREEN_CLOCK_VIEW;
            } else if (ev == BUTTON_RIGHT) {
                if (fi < 5) self->clock_field++;
            } else if (ev == BUTTON_UP) {
                *fields[fi] = (*fields[fi] < mx[fi]) ? *fields[fi] + 1 : 0;
            } else if (ev == BUTTON_DOWN) {
                *fields[fi] = (*fields[fi] > 0) ? *fields[fi] - 1 : mx[fi];
            } else if (ev == BUTTON_OK) {
                ds3231_time_t t = current_time;
                t.hours   = self->edit_h;
                t.minutes = self->edit_m;
                t.seconds = self->edit_s;
                t.date    = self->edit_day;
                t.month   = self->edit_mo;
                t.year    = self->edit_yr;
                ds3231_write(&t);
                self->screen = SCREEN_CLOCK_VIEW;
            }
            render_clock_set(self, display);
            break;
        }

        case SCREEN_MUSIC:
            if (ev == BUTTON_LEFT) {
                music_playing = 0;
                self->screen  = SCREEN_HOME;
            } else if (ev == BUTTON_OK) {
                music_playing ^= 1;
            }
            render_music(display);
            break;

        case SCREEN_SNAKE:
            snake_tick(ev, display, tick);
            if (snake_wants_exit())
                self->screen = SCREEN_HOME;
            break;

        case SCREEN_SETTINGS:
            if (ev == BUTTON_UP   && self->settings_cursor > 0) self->settings_cursor--;
            if (ev == BUTTON_DOWN && self->settings_cursor < 0) self->settings_cursor++;
            if (ev == BUTTON_LEFT) self->screen = SCREEN_HOME;
            if (ev == BUTTON_OK && self->settings_cursor == 0)
                self->screen = SCREEN_BRIGHTNESS;
            render_settings(self, display);
            break;

        case SCREEN_BRIGHTNESS:
            if (ev == BUTTON_LEFT)  self->screen = SCREEN_SETTINGS;
            if (ev == BUTTON_OK)    brightness_adaptive ^= 1;
            if (!brightness_adaptive) {
                if (ev == BUTTON_UP)
                    brightness_manual = (brightness_manual <= 245) ? brightness_manual + 10 : 255;
                if (ev == BUTTON_DOWN)
                    brightness_manual = (brightness_manual >= 10)  ? brightness_manual - 10 : 0;
            }
            render_brightness(display);
            break;

        case SCREEN_SMS_LIST:
            if (!self->sms_loaded) {
                uint8_t result   = gsm_sms_list(self->sms_indices, SMS_MAX);
                self->sms_error  = (result == 0xFF);
                self->sms_count  = self->sms_error ? 0 : result;
                self->sms_cursor = 0;
                self->sms_loaded = 1;
            }
            if (ev == BUTTON_LEFT) {
                self->sms_error = 0;
                self->screen = SCREEN_HOME;
            } else if (ev == BUTTON_UP && self->sms_cursor > 0) {
                self->sms_cursor--;
            } else if (ev == BUTTON_DOWN && self->sms_cursor < self->sms_count - 1) {
                self->sms_cursor++;
            } else if (ev == BUTTON_OK && self->sms_count > 0) {
                gsm_sms_read(self->sms_indices[self->sms_cursor],
                             self->sms_sender, sizeof(self->sms_sender),
                             self->sms_body,   sizeof(self->sms_body));
                self->screen = SCREEN_SMS_READ;
            }
            render_sms_list(self, display);
            break;

        case SCREEN_SMS_READ:
            if (ev == BUTTON_LEFT) {
                gsm_sms_delete(self->sms_indices[self->sms_cursor]);
                self->sms_loaded = 0;
                self->screen = SCREEN_SMS_LIST;
            }
            render_sms_read(self, display);
            break;

        case SCREEN_DIALER:
            if (self->dial_calling) {
                if (ev == BUTTON_OK) {
                    gsm_hangup();
                    self->dial_calling = 0;
                }
            } else {
                if (ev == BUTTON_LEFT) {
                    if (self->dial_len > 0) {
                        self->dial_buf[--self->dial_len] = '\0';
                    } else {
                        self->screen = SCREEN_HOME;
                    }
                } else if (ev == BUTTON_RIGHT && self->dial_len < DIAL_MAX) {
                    self->dial_buf[self->dial_len++] = '0';
                    self->dial_buf[self->dial_len]   = '\0';
                } else if (ev == BUTTON_UP) {
                    if (self->dial_len == 0) {
                        self->dial_buf[self->dial_len++] = '+';
                        self->dial_buf[self->dial_len]   = '\0';
                    } else {
                        self->dial_buf[self->dial_len - 1] =
                            digit_inc(self->dial_buf[self->dial_len - 1],
                                      self->dial_len == 1);
                    }
                } else if (ev == BUTTON_DOWN) {
                    if (self->dial_len == 0) {
                        self->dial_buf[self->dial_len++] = '9';
                        self->dial_buf[self->dial_len]   = '\0';
                    } else {
                        self->dial_buf[self->dial_len - 1] =
                            digit_dec(self->dial_buf[self->dial_len - 1],
                                      self->dial_len == 1);
                    }
                } else if (ev == BUTTON_OK && self->dial_len > 0) {
                    if (gsm_call(self->dial_buf)) {
                        self->dial_calling = 1;
                        self->dial_error   = 0;
                    } else {
                        self->dial_error = 1;
                    }
                } else if (ev == BUTTON_OK && self->dial_error) {
                    self->dial_error = 0;
                }
            }
            render_dialer(self, display);
            break;
    }
}
