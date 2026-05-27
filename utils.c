#include "utils.h"
#include "adc.h"
#include <avr/io.h>

uint16_t myAnalogRead(uint8_t channel)
{
    // ADC channels 0-5 map directly to PC0-PC5; must be input with no pull-up
    DDRC  &= ~(1 << channel);
    PORTC &= ~(1 << channel);

    adc_start(channel);
    while (!adc_is_ready());
    return adc_read();
}