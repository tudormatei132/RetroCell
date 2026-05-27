#pragma once
#include <avr/io.h>
#define KEYBOARD_IDX PC0
#define KEYBOARD_PIN PINC
#define KEYBOARD_PORT PORTC
#define KEYBOARD_DDR DDRC

typedef enum {
    BUTTON_DOWN = 0,
    BUTTON_LEFT,
    BUTTON_RIGHT,
    BUTTON_UP,
    BUTTON_OK,
    BUTTON_NONE
} button_t;

void keyboard_init();
button_t keyboard_read();