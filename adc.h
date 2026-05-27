#pragma once
#include <stdint.h>

void adc_init();
void adc_auto_trigger_enable(uint8_t channel);
void adc_start(uint8_t channel);
uint8_t adc_is_ready();
uint16_t adc_read();