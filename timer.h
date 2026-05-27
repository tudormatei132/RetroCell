#pragma once
#include <avr/io.h>

// Fast PWM on PD5 (OCR0B) for backlight brightness control
void timer0_init();
// 1ms CTC interrupt (OCR1A=249, prescaler /64) for scheduler tick
void timer1_init();
// CTC toggle on PD3 (OCR2B) for buzzer output
void timer2_init();
