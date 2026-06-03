#include <stdint.h>
#include "keyboard.h"

// I/O ports
static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

// Basic US keyboard scancode set 1
static const char keymap[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`', 0,'\\',
    'z','x','c','v','b','n','m',',','.','/', 0, '*', 0,' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    // rest unused
};

static int shift = 0;

char keyboard_getchar(void) {
    uint8_t scancode = 0;

    while (1) {
        if (inb(0x64) & 1) { // output buffer full
            scancode = inb(0x60);

            // Key release
            if (scancode & 0x80) {
                scancode &= 0x7F;
                if (scancode == 42 || scancode == 54) { // shift released
                    shift = 0;
                }
                continue;
            }

            // Key press
            if (scancode == 42 || scancode == 54) { // shift pressed
                shift = 1;
                continue;
            }

            char c = keymap[scancode];
            if (c == 0)
                continue;

            // Apply shift rules
            if (shift) {
                // Uppercase letters
                if (c >= 'a' && c <= 'z')
                    c -= 32;

                // Shifted symbols
                switch (c) {
                    case '1': c = '!'; break;
                    case '2': c = '@'; break;
                    case '3': c = '#'; break;
                    case '4': c = '$'; break;
                    case '5': c = '%'; break;
                    case '6': c = '^'; break;
                    case '7': c = '&'; break;
                    case '8': c = '*'; break;
                    case '9': c = '('; break;
                    case '0': c = ')'; break;
                    case '-': c = '_'; break;
                    case '=': c = '+'; break; // ⭐ THIS FIXES YOUR ISSUE
                    case '[': c = '{'; break;
                    case ']': c = '}'; break;
                    case '\\': c = '|'; break;
                    case ';': c = ':'; break;
                    case '\'': c = '"'; break;
                    case ',': c = '<'; break;
                    case '.': c = '>'; break;
                    case '/': c = '?'; break;
                    case '`': c = '~'; break;
                }
            }

            return c;
        }
    }
}