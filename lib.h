#pragma once
#include <stddef.h>
#include <stdint.h>

void *my_memset(void *s, uint8_t c, size_t n);
int min(int a, int b);
int max(int a, int b);
uint8_t convert_string_to_fit(char *dest, char *str, uint8_t height, uint8_t width, uint8_t x, uint8_t y, uint8_t keepX, uint8_t spaceX, uint8_t spaceY);