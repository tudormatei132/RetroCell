#pragma once
#include <stdint.h>
#include "display.h"
#include "keyboard.h"

void    snake_init(uint32_t tick, uint32_t seed);
void    snake_tick(button_t ev, display_driver_t *d, uint32_t tick);
uint8_t snake_wants_exit(void);
