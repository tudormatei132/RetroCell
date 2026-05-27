#include "nokia5110.h"

#define HEIGHT 48
#define WIDTH 84






void nokia_context_create(nokia_context* self, uint8_t pins[5], volatile uint8_t *ddrs[5], 
                          volatile uint8_t *ports[3])
{
    self->pin_cs = pins[0];
    self->pin_dc = pins[1];
    self->pin_data = pins[2];
    self->pin_clk = pins[3];
    self->pin_rst = pins[4];

    self->ddr_cs = ddrs[0];
    self->ddr_dc = ddrs[1];
    self->ddr_data = ddrs[2];
    self->ddr_clk = ddrs[3];
    self->ddr_rst = ddrs[4];

    self->port_cs = ports[0];
    self->port_dc = ports[1];
    self->port_rst = ports[2];
}

void spi_init(nokia_context *ctx)
{
    *(ctx->ddr_data) |= (1 << ctx->pin_data);
    *(ctx->ddr_clk) |= (1 << ctx->pin_clk);
    *(ctx->ddr_cs) |= (1 << ctx->pin_cs);

    SPCR |= (1 << SPE) | (1 << MSTR) | (1 << SPR0);
}

void nokia_init(display_driver_t *self)
{
    spi_init(self->ctx);

    nokia_context *ctx = (nokia_context *)self->ctx;
    *(ctx->ddr_rst) |= (1 << ctx->pin_rst);
    *(ctx->ddr_dc) |= (1 << ctx->pin_dc);
    *(ctx->port_cs) |= (1 << ctx->pin_cs);

    *(ctx->port_rst) &= ~(1 << ctx->pin_rst);
    _delay_ms(20);
    *(ctx->port_rst) |= (1 << ctx->pin_rst);

    
    self->set_pixel = nokia_set_pixel;
    self->clear = nokia_clear;
    self->update = nokia_update;
    self->shouldUpdate = 1;

    nokia_write(self, 0x21, 0);
    nokia_write(self, 0xB1, 0);
    nokia_write(self, 0x04, 0);
    nokia_write(self, 0x14, 0);
    nokia_write(self, 0x20, 0);
    nokia_write(self, 0x0C, 0);

}

void spi_write(uint8_t data)
{
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
}

void nokia_write(display_driver_t *self, uint8_t data, uint8_t is_data)
{
    nokia_context *ctx = (nokia_context *)self->ctx;
    if (is_data) {
        *(ctx->port_dc) |= (1 << ctx->pin_dc);
    } else {
        *(ctx->port_dc) &= ~(1 << ctx->pin_dc);
    }

    *(ctx->port_cs) &= ~(1 << ctx->pin_cs);
    spi_write(data);
    *(ctx->port_cs) |= (1 << ctx->pin_cs);

}

uint8_t nokia_set_pixel(display_driver_t *self, uint8_t x, uint8_t y, uint8_t set)
{
    if (x >= WIDTH) {
        return 1;
    }

    if (y >= HEIGHT) {
        return 2;
    }

    nokia_context *ctx = self->ctx;

    uint16_t index = x + (y / 8) * WIDTH;
    if (set) {
        ctx->buffer[index] |= 1 << (y % 8);
    } else {
        ctx->buffer[index] &= ~(1 << (y % 8));
    }
    return 0;
}

void nokia_update(display_driver_t *self)
{

    nokia_write(self, 0x80, 0);
    nokia_write(self, 0x40, 0);

    for (uint16_t i = 0; i < sizeof(((nokia_context *)self->ctx)->buffer); i++) {
        nokia_write(self, ((nokia_context *)self->ctx)->buffer[i], 1);
    }
}
void nokia_clear(display_driver_t *self)
{
    my_memset(((nokia_context *)self->ctx)->buffer, 0, WIDTH * HEIGHT / 8);
   
}