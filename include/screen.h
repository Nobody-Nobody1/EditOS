#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

// Clear the 320x200 graphics framebuffer (Mode 13h)
void screen_clear(uint8_t color);

// Draw a single pixel
void screen_putpixel(int x, int y, uint8_t color);

// Draw rectangle outline
void screen_draw_rect(int x, int y, int w, int h, uint8_t color);

// Fill rectangle
void screen_fill_rect(int x, int y, int w, int h, uint8_t color);

// Draw a single 8x8 character at pixel coordinates
void screen_putc_at(int x, int y, char c, uint8_t color);

// Draw a string at pixel coordinates
void screen_print_at(int x, int y, const char* text, uint8_t color);

// Draw a simple mouse cursor (3 pixels)
void draw_mouse_cursor(int x, int y);

#endif