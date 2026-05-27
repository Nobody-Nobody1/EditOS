#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

// Clear the entire screen with a background color
void screen_clear(uint8_t color);

// Print a single character at the current cursor position
void screen_put(char c, uint8_t color);

// Print a null‑terminated string
void screen_print(const char* msg, uint8_t color);

void screen_putc(char c, uint8_t color);

#endif