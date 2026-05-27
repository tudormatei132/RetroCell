#include "timer.h"

void timer0_init()
{
  
  TCCR0A = (3 << WGM00);
  TCCR0A |= (1 << COM0B1);
  TCCR0B = (1 << CS00);
  
  DDRD |= (1 << PD5);
}

void timer2_init()
{
    DDRD |= (1 << PD3);
    TCCR2A = (1 << WGM21);
    TCCR2A |= (1 << COM2B0);
    TCCR2B = 0;
}

void timer1_init()
{
  TCCR1A = 0;
  TCCR1B |= (1 << WGM12) | (1 << CS11) | (1 << CS10);
  OCR1A = 249;
  TIMSK1 |= (1 << OCIE1A);
}