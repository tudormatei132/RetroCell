#pragma once
#include <stdint.h>
#include <avr/io.h>
#include <util/delay.h>
#include "display_driver.h"
#include "lib.h"


typedef struct {
    uint8_t buffer[504];

    uint8_t pin_cs;
    uint8_t pin_dc;
    uint8_t pin_data;
    uint8_t pin_clk;
    uint8_t pin_rst;

    volatile uint8_t *ddr_cs;
    volatile uint8_t *ddr_dc;
    volatile uint8_t *ddr_data;
    volatile uint8_t *ddr_clk;
    volatile uint8_t *ddr_rst;

    volatile uint8_t *port_cs;
    volatile uint8_t *port_dc;
    volatile uint8_t *port_rst;

} nokia_context;



void spi_init(nokia_context *ctx);
void nokia_init(display_driver_t *self);
void spi_write(uint8_t data);
void nokia_write(display_driver_t *self, uint8_t data, uint8_t is_data);
uint8_t nokia_set_pixel(display_driver_t *self, uint8_t x, uint8_t y, uint8_t set);
void nokia_update(display_driver_t *self);
void nokia_clear(display_driver_t *self);

void nokia_context_create(nokia_context* self, uint8_t pins[5], volatile uint8_t *ddrs[5], volatile uint8_t *ports[3]);


