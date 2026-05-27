#pragma once
#include <stdint.h>

#include <avr/pgmspace.h>


typedef struct display_driver_s{
    void *ctx;
    void (*init)(struct display_driver_s* self);
    void (*clear)(struct display_driver_s* self);
    uint8_t (*set_pixel)(struct display_driver_s* self, uint8_t x, uint8_t y, uint8_t set);
    void (*update)(struct display_driver_s* self);
    uint8_t shouldUpdate;
} display_driver_t;

void create_display_driver(display_driver_t* self, void *ctx, void (*init)(display_driver_t* self), 
                           void (*clear)(display_driver_t* self), uint8_t (*set_pixel)(display_driver_t* self,
                           uint8_t x, uint8_t y, uint8_t set), void (*update)(display_driver_t* self));


