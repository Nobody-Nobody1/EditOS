#include <stdint.h>

#define VGA_MEMORY 0xB8000
#define VGA_WIDTH 80

static uint16_t* vga = (uint16_t*)VGA_MEMORY;
static int cursor = 0;

void vga_put(char c, uint8_t color) {
    if (c == '\n') {
        cursor = (cursor / VGA_WIDTH + 1) * VGA_WIDTH;
        return;
    }
    vga[cursor++] = (color << 8) | c;
}

void vga_print(const char* s, uint8_t color) {
    while (*s) vga_put(*s++, color);
}

void kernel_main() {
    vga_print("[KERNEL] EditOS kernel started\n", 0x0A);
    vga_print("[KERNEL] VGA text mode OK\n", 0x0A);
}