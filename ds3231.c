#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "ds3231.h"
#include <avr/io.h>
#include <util/delay.h>

// SCL = PC4, SDA = PC5 (open-drain: drive low via DDR, release high via input + extern pull-up)
#define SCL_PIN  PC4
#define SDA_PIN  PC5

#define SCL_LOW()   do { DDRC |=  (1 << SCL_PIN); PORTC &= ~(1 << SCL_PIN); } while(0)
#define SCL_HIGH()  do { DDRC &= ~(1 << SCL_PIN); PORTC &= ~(1 << SCL_PIN); } while(0)
#define SDA_LOW()   do { DDRC |=  (1 << SDA_PIN); PORTC &= ~(1 << SDA_PIN); } while(0)
#define SDA_HIGH()  do { DDRC &= ~(1 << SDA_PIN); PORTC &= ~(1 << SDA_PIN); } while(0)
#define SDA_READ()  (PINC & (1 << SDA_PIN))

#define I2C_DELAY() _delay_us(5)    // ~100kHz

#define DS3231_ADDR 0x68

static void i2c_start(void)
{
    SDA_HIGH(); I2C_DELAY();
    SCL_HIGH(); I2C_DELAY();
    SDA_LOW();  I2C_DELAY();
    SCL_LOW();  I2C_DELAY();
}

static void i2c_stop(void)
{
    SDA_LOW();  I2C_DELAY();
    SCL_HIGH(); I2C_DELAY();
    SDA_HIGH(); I2C_DELAY();
}

// Returns 1 if ACK received
static uint8_t i2c_write_byte(uint8_t byte)
{
    for (uint8_t i = 0; i < 8; i++) {
        if (byte & 0x80) SDA_HIGH(); else SDA_LOW();
        I2C_DELAY();
        SCL_HIGH(); I2C_DELAY();
        SCL_LOW();  I2C_DELAY();
        byte <<= 1;
    }
    SDA_HIGH(); I2C_DELAY();
    SCL_HIGH(); I2C_DELAY();
    uint8_t ack = !SDA_READ();
    SCL_LOW();  I2C_DELAY();
    return ack;
}

// send_ack=1 for ACK (more bytes follow), 0 for NACK (last byte)
static uint8_t i2c_read_byte(uint8_t send_ack)
{
    uint8_t byte = 0;
    SDA_HIGH();
    for (uint8_t i = 0; i < 8; i++) {
        byte <<= 1;
        SCL_HIGH(); I2C_DELAY();
        if (SDA_READ()) byte |= 1;
        SCL_LOW();  I2C_DELAY();
    }
    if (send_ack) SDA_LOW(); else SDA_HIGH();
    I2C_DELAY();
    SCL_HIGH(); I2C_DELAY();
    SCL_LOW();  I2C_DELAY();
    SDA_HIGH();
    return byte;
}

static uint8_t bcd2dec(uint8_t bcd) { return (bcd >> 4) * 10 + (bcd & 0x0F); }
static uint8_t dec2bcd(uint8_t dec) { return ((dec / 10) << 4) | (dec % 10); }

void ds3231_init(void)
{
    PORTC &= ~((1 << SCL_PIN) | (1 << SDA_PIN));
    DDRC  &= ~((1 << SCL_PIN) | (1 << SDA_PIN));
}

uint8_t ds3231_read(ds3231_time_t *t)
{
    i2c_start();
    if (!i2c_write_byte(DS3231_ADDR << 1))       { i2c_stop(); return 0; }
    if (!i2c_write_byte(0x00))                   { i2c_stop(); return 0; }

    i2c_start();
    if (!i2c_write_byte((DS3231_ADDR << 1) | 1)) { i2c_stop(); return 0; }

    t->seconds = bcd2dec(i2c_read_byte(1) & 0x7F);
    t->minutes = bcd2dec(i2c_read_byte(1) & 0x7F);
    t->hours   = bcd2dec(i2c_read_byte(1) & 0x3F);
    i2c_read_byte(1);                               // skip day-of-week
    t->date    = bcd2dec(i2c_read_byte(1) & 0x3F);
    t->month   = bcd2dec(i2c_read_byte(1) & 0x1F);
    t->year    = bcd2dec(i2c_read_byte(0));

    i2c_stop();
    return 1;
}

uint8_t ds3231_write(const ds3231_time_t *t)
{
    i2c_start();
    if (!i2c_write_byte(DS3231_ADDR << 1)) { i2c_stop(); return 0; }
    if (!i2c_write_byte(0x00))             { i2c_stop(); return 0; }

    i2c_write_byte(dec2bcd(t->seconds));
    i2c_write_byte(dec2bcd(t->minutes));
    i2c_write_byte(dec2bcd(t->hours));
    i2c_write_byte(1);                      // day-of-week placeholder
    i2c_write_byte(dec2bcd(t->date));
    i2c_write_byte(dec2bcd(t->month));
    i2c_write_byte(dec2bcd(t->year));

    i2c_stop();
    return 1;
}
