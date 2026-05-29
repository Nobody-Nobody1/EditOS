#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

void screen_clear(uint8_t color);
void screen_put(char c, uint8_t color);
void screen_print(const char* msg, uint8_t color);
void screen_putc(char c, uint8_t color);
void screen_backspace(void);
void screen_print_uint(uint32_t n);


#endif