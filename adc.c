#include "adc.h"
#include <avr/io.h>

void adc_init()
{
    ADMUX = 0;
    ADCSRB = 0;
    ADMUX |= (1 << REFS0);
    ADCSRA |= (7 << ADPS0) | (1 << ADEN);
}

void adc_auto_trigger_enable(uint8_t channel)
{
    DDRC &= ~(1 << PC5);
    PORTC &= ~(1 << PC5);
    channel &= 0b00000111;
    ADMUX &= ~(7 << MUX0);
    ADMUX |= channel;
    ADCSRA |= (1 << ADATE);
    ADCSRA |= (1 << ADIE);

    ADCSRB = (3 << ADTS0);    
    ADCSRA |= (1 << ADSC);
}


void adc_start(uint8_t channel) {
    channel &= 0x07;
    ADMUX &= ~(7 << MUX0);
    ADMUX |= channel;
    ADCSRA |= (1 << ADSC); 
}

uint8_t adc_is_ready()
{
    return !(ADCSRA & (1 << ADSC));
}

uint16_t adc_read()
{
    return ADC;
}