#include "keyboard.h"
#include "utils.h"

#define KEYBOARD_ADC_CH  0

#define THR_DOWN   15
#define THR_LEFT   530
#define THR_RIGHT  775
#define THR_UP     830
#define THR_OK     690

void keyboard_init()
{
    KEYBOARD_DDR  &= ~(1 << KEYBOARD_IDX);
    KEYBOARD_PORT &= ~(1 << KEYBOARD_IDX);
}

button_t keyboard_read()
{
    uint16_t val = myAnalogRead(KEYBOARD_ADC_CH);

    if      (val < THR_DOWN)  return BUTTON_DOWN;
    else if (val < THR_LEFT)  return BUTTON_LEFT;
    else if (val < THR_OK)    return BUTTON_UP;
    else if (val < THR_RIGHT) return BUTTON_OK;
    else if (val < THR_UP)    return BUTTON_RIGHT;
    else                      return BUTTON_NONE;
}
