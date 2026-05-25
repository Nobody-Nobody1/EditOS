#include <stdint.h>

__attribute__((section(".text.kernel_main")))
void kernel_main(void) {
    volatile uint16_t* vga = (uint16_t*)0xB8000;
    const char* msg = "EditOS kernel loaded!";
    uint16_t attr = (0x0F << 8);
    int i = 0;

    for (int j = 0; j < 80 * 25; j++) {
        vga[j] = attr | ' ';
    }

    while (msg[i]) {
        vga[i] = attr | msg[i];
        i++;
    }

    while (1) {
        __asm__ __volatile__("hlt");
    }
}