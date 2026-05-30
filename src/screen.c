#include <stdint.h>
#include "screen.h"

static volatile uint16_t* const VGA = (uint16_t*)0xB8000;

static int cursor_x = 0;
static int cursor_y = 0;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

static void move_cursor() {
    uint16_t pos = cursor_y * 80 + cursor_x;

    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));

    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void scroll(uint8_t color) {
    uint16_t blank = (color << 8) | ' ';

    // Move each line up
    for (int y = 1; y < 25; y++) {
        for (int x = 0; x < 80; x++) {
            VGA[(y - 1) * 80 + x] = VGA[y * 80 + x];
        }
    }

    // Clear last line
    for (int x = 0; x < 80; x++) {
        VGA[(24 * 80) + x] = blank;
    }

    cursor_y = 24;
}

void screen_clear(uint8_t color) {
    uint16_t blank = (color << 8) | ' ';

    for (int i = 0; i < 80 * 25; i++)
        VGA[i] = blank;

    cursor_x = 0;
    cursor_y = 0;
    move_cursor();
}

void screen_put(char c, uint8_t color) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    }
    else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            VGA[cursor_y * 80 + cursor_x] = (color << 8) | ' ';
        }
    }
    else {
        VGA[cursor_y * 80 + cursor_x] = (color << 8) | c;
        cursor_x++;

        if (cursor_x >= 80) {
            cursor_x = 0;
            cursor_y++;
        }
    }

    if (cursor_y >= 25) {
        scroll(color);
    }

    move_cursor();
}

void screen_print(const char* msg, uint8_t color) {
    int i = 0;
    while (msg[i]) {
        screen_put(msg[i], color);
        i++;
    }
}

void screen_putc(char c, uint8_t color) {
    screen_put(c, color);
}

void screen_backspace(void) {
    // Move cursor left
    if (cursor_x > 0) {
        cursor_x--;
    } else {
        return; // nothing to erase
    }

    // Replace character with space
    screen_putc(' ', 0x0F);

    // Move cursor back again
    cursor_x--;
    move_cursor();
}

void screen_print_uint(uint32_t n) {
    char buf[16];
    int i = 0;

    if (n == 0) {
        screen_putc('0', 0x0F);
        return;
    }

    while (n > 0 && i < 15) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }

    while (i--)
        screen_putc(buf[i], 0x0F);
}

int screen_get_x(void) {
    return cursor_x;
}

int screen_get_y(void) {
    return cursor_y;
}

void screen_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
    move_cursor();
}