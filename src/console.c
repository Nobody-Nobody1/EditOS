#include <stdint.h>

static uint16_t* const VGA = (uint16_t*)0xB8000;
static int cursor = 0;

static uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | (uint16_t)color << 8;
}

void console_clear(void) {
    for (int i = 0; i < 80 * 25; i++)
        VGA[i] = vga_entry(' ', 0x07);
    cursor = 0;
}

void console_putc(char c) {
    if (c == '\n') {
        cursor = (cursor / 80 + 1) * 80;
        return;
    }
    VGA[cursor++] = vga_entry(c, 0x0F);
}

void console_write(const char* s) {
    while (*s)
        console_putc(*s++);
}