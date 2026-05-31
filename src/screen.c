#include <stdint.h>
#include "screen.h"

#define VGA_ADDRESS   0xA0000
#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 200

// Minimal 8x8 font (you can expand this later)
unsigned char font8x8_basic[128][8] = {
    [32] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // space
    [33] = {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // !
    // add more glyphs as needed
};

void screen_clear(uint8_t color) {
    uint8_t* vga = (uint8_t*)VGA_ADDRESS;
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        vga[i] = color;
    }
}

void screen_putpixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= SCREEN_WIDTH) return;
    if (y < 0 || y >= SCREEN_HEIGHT) return;

    uint8_t* vga = (uint8_t*)VGA_ADDRESS;
    vga[y * SCREEN_WIDTH + x] = color;
}

void screen_draw_rect(int x, int y, int w, int h, uint8_t color) {
    for (int i = 0; i < w; i++) {
        screen_putpixel(x + i, y, color);
        screen_putpixel(x + i, y + h - 1, color);
    }
    for (int j = 0; j < h; j++) {
        screen_putpixel(x, y + j, color);
        screen_putpixel(x + w - 1, y + j, color);
    }
}

void screen_fill_rect(int x, int y, int w, int h, uint8_t color) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            screen_putpixel(x + i, y + j, color);
        }
    }
}

void screen_putc_at(int x, int y, char c, uint8_t color) {
    unsigned char *glyph = font8x8_basic[(unsigned char)c];

    for (int row = 0; row < 8; row++) {
        unsigned char bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (bits & (1 << col)) {
                screen_putpixel(x + col, y + row, color);
            }
        }
    }
}

void screen_print_at(int x, int y, const char* text, uint8_t color) {
    int cx = x;
    int cy = y;

    for (int i = 0; text[i]; i++) {
        if (text[i] == '\n') {
            cy += 8;
            cx = x;
            continue;
        }
        screen_putc_at(cx, cy, text[i], color);
        cx += 8;
    }
}

void draw_mouse_cursor(int x, int y) {
    screen_putpixel(x, y, 0x0F);
    screen_putpixel(x+1, y, 0x0F);
    screen_putpixel(x, y+1, 0x0F);
}