#include <stdint.h>
#include <stddef.h>
#include <console.h>

static uint16_t* vga_buffer = (uint16_t*)0xB8000;
static uint8_t console_color = 0;
static size_t cursor_row = 0;
static size_t cursor_col = 0;

static uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

void console_set_color(uint8_t fg, uint8_t bg) {
    console_color = fg | (bg << 4);
}

void console_clear() {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_entry(' ', console_color);
        }
    }
    cursor_row = 0;
    cursor_col = 0;
}

static void console_scroll() {
    if (cursor_row < VGA_HEIGHT)
        return;

    for (size_t y = 1; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[(y - 1) * VGA_WIDTH + x] =
                vga_buffer[y * VGA_WIDTH + x];
        }
    }

    for (size_t x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] =
            vga_entry(' ', console_color);
    }

    cursor_row = VGA_HEIGHT - 1;
}

void console_put_char(char c) {
    if (c == '\n') {
        cursor_row++;
        cursor_col = 0;
        console_scroll();
        return;
    }

    vga_buffer[cursor_row * VGA_WIDTH + cursor_col] =
        vga_entry(c, console_color);

    cursor_col++;
    if (cursor_col >= VGA_WIDTH) {
        cursor_col = 0;
        cursor_row++;
        console_scroll();
    }
}

void console_write(const char* str) {
    while (*str) {
        console_put_char(*str++);
    }
}

void console_write_color(const char* str, uint8_t fg, uint8_t bg) {
    uint8_t old_color = console_color;
    console_set_color(fg, bg);
    console_write(str);
    console_color = old_color;
}

void console_init() {
    console_set_color(CONSOLE_COLOR_LIGHT_GRAY, CONSOLE_COLOR_BLACK);
    console_clear();
}