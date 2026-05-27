#pragma once
#include <stdint.h>
#include <avr/io.h>


void buzzer_set_frequency(int freq);
void buzzer_stop();
void buzzer_start();