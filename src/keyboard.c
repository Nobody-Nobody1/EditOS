#include <stdint.h>
#include "keyboard.h"

static const char scancode_table[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t', 'q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`', 0, '\\',
    'z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' ',
    // rest unused
};

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline uint8_t keyboard_has_data() {
    // Status port 0x64, bit 0 = output buffer full
    return inb(0x64) & 0x01;
}

char keyboard_getchar() {
    uint8_t scancode;

    // Wait until keyboard has data
    while (!(inb(0x64) & 1))
        ;

    scancode = inb(0x60);

    // Ignore key releases (break codes)
    if (scancode & 0x80)
        return 0;

    // Ignore scancodes outside table
    if (scancode >= 58)
        return 0;

    char c = scancode_table[scancode];

    // Ignore control chars except backspace/newline
    if (c < 32 && c != '\b' && c != '\n')
        return 0;

    return c;
}