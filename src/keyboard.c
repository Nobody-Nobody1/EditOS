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
    char c = 0;

    // 1) Wait for a valid "make" (key press) scancode
    while (1) {
        if (!keyboard_has_data())
            continue;

        scancode = inb(0x60);

        // Ignore key releases
        if (scancode & 0x80)
            continue;

        // Ignore scancodes outside table
        if (scancode >= 58)
            continue;

        c = scancode_table[scancode];

        // Ignore control chars except backspace/newline
        if (c < 32 && c != '\b' && c != '\n')
            continue;

        break;
    }

    // 2) Wait for the key to be released to avoid auto‑repeat spam
    while (1) {
        if (!keyboard_has_data())
            continue;

        uint8_t rel = inb(0x60);

        if ((rel & 0x80) && ((rel & 0x7F) == scancode))
            break;
    }

    return c;
}