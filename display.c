#include "display.h"
#include "font.h"


void display_init(display_driver_t *self)
{
    self->init(self);
}
uint8_t display_set_pixel(display_driver_t *self, uint8_t x, uint8_t y, uint8_t set)
{
    return self->set_pixel(self, x, y, set);
}


void display_put_char_small(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c)
{
    if (c < 32 || c > 132) {
        c = 32;
    }

    uint16_t idx = (c - 32) * 3;

    for (uint8_t i = 0; i < 3; i++) {
        uint8_t col = pgm_read_byte(&(font3x5[idx + i]));
        for (uint8_t j = 0; j < 5; j++) {
            if (col & (1 << j)) {
                display_set_pixel(self, x + i, y + j, 1);
            } else {
                display_set_pixel(self, x + i, y + j, 0);
            }
        }
    }

}

void display_put_char_big(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c)
{
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t col = pgm_read_byte(&(font5x7[c - 32][i]));
        for (uint8_t j = 0; j < 7; j++) {
            display_set_pixel(self, x + i, y + j, col & (1 << j));
        }
    }
}


void display_put_char_medium(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c)
{
    if (c < 32 || c > 132) {
        c = 32;
    }



    for (uint8_t i = 0; i < 4; i++) {
        uint8_t col = pgm_read_byte(&(font4x6[c - 32][i]));
        for (uint8_t j = 0; j < 6; j++) {
            uint8_t res = display_set_pixel(self, x + i, y + j, col & (1 << j));
            if (!res || res == 2) {
                continue;
            }
            if (res == 1) {
                continue;
            }

        }
    }
}

void display_put_char(display_driver_t *self, uint8_t x, uint8_t y, unsigned char c)
{
    #ifdef SMALL_FONT
    display_put_char_small(self, x, y, c);
    #endif

    #ifdef BIG_FONT
    display_put_char_big(self, x, y, c);
    #endif

    #ifdef MED_FONT
    display_put_char_medium(self, x, y, c);
    #endif
}
void display_put_string(display_driver_t *self, uint8_t x, uint8_t y, unsigned char* str, uint8_t keepX)
{
    uint8_t spaceX, spaceY;
    #ifdef BIG_FONT
    spaceX = 6;
    spaceY = 8;
    #endif

    #ifdef SMALL_FONT
    spaceX = 4;
    spaceY = 6;
    #endif

    #ifdef MED_FONT
    spaceX = 5;
    spaceY = 7;
    #endif
    uint8_t tempX = x;
    while (*str) {
        if (*str == '\n') {
            if (keepX) {
                tempX = x;
            } else {
                tempX = 0;
            }
            y+= spaceY;
            str++;
            continue;
            
        }
        display_put_char(self, tempX, y, *str);
        tempX += spaceX;
        str++;
    }
    cursor_pos.x = tempX;
    cursor_pos.y = y;
}

void display_update(display_driver_t *self)
{
    if (self->shouldUpdate) {
        self->update(self);
        self->shouldUpdate = 0;
    }
}
void display_clear(display_driver_t *self)
{
    self->clear(self);
    cursor_pos.x = 0;
    cursor_pos.y = 0;
}

void display_setUpdate(display_driver_t *self)
{
    self->shouldUpdate = 1;
}

void display_clearUpdate(display_driver_t *self)
{
    self->shouldUpdate = 0;
}

void display_put_string_nextl(display_driver_t *self, unsigned char* str)
{
    uint8_t spaceY;
    #ifdef BIG_FONT

    spaceY = 8;
    #endif

    #ifdef SMALL_FONT
   
    spaceY = 6;
    #endif

    #ifdef MED_FONT
    spaceY = 7;
    #endif
    display_put_string(self, 0, cursor_pos.y + spaceY, str, 1);
}


void display_put_string_samel(display_driver_t *self, unsigned char* str)
{
    
}