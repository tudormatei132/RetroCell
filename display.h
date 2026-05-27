#pragma once
#include "display_driver.h"
#include "cons_display.h"
#ifdef NOKIA_DISPLAY
#include "nokia5110.h"
#endif


typedef struct {
    uint8_t x;
    uint8_t y;
} display_pos;


display_pos cursor_pos;

void display_init(display_driver_t *self);
uint8_t display_set_pixel(display_driver_t *self, uint8_t x, uint8_t y, uint8_t set);
void display_put_char(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c);
void display_put_char_big(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c);
void display_put_char_small(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c);
void display_put_char_medium(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c);
void display_put_string(display_driver_t *self, uint8_t x, uint8_t y, unsigned char* str, uint8_t keepX);
void display_update(display_driver_t *self);
void display_clear(display_driver_t *self);
void display_setUpdate(display_driver_t *self);
void display_clearUpdate(display_driver_t *self);
void display_put_string_nextl(display_driver_t *self, unsigned char* str);
void display_put_string_samel(display_driver_t *self, unsigned char* str);