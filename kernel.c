#include <stdint.h>

void kernel_main() {
    volatile uint16_t* vga = (uint16_t*)0xB8000;
    const char* msg = "EditOS kernel loaded!";
    int i = 0;

    while (msg[i]) {
        vga[i] = (0x0F << 8) | msg[i];
        i++;
    }

    while (1) {
        __asm__ __volatile__("hlt");
    }
}