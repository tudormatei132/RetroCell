#include "display_driver.h"



void create_display_driver(display_driver_t* self, void *ctx, void (*init)(display_driver_t* self), 
                           void (*clear)(display_driver_t* self), uint8_t (*set_pixel)(display_driver_t* self, uint8_t x, uint8_t y, uint8_t set),
                           void (*update)(display_driver_t* self))
{
    self->ctx = ctx;
    self->init = init;
    self->clear = clear;
    self->set_pixel = set_pixel;
    self->update = update;
    self->shouldUpdate = 1;
}

