#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

void screen_clear(uint8_t color);
void screen_print(const char* msg, uint8_t color);

#endif