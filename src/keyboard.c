#include <stdint.h>
#include "keyboard.h"

static const char scancode_table[128] = {
    0,27,'1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',0,
    'a','s','d','f','g','h','j','k','l',';','\'','`',0,'\\',
    'z','x','c','v','b','n','m',',','.','/',0,'*',0,' ',
};

static int ctrl_down = 0;
static int shift_down = 0;
static int alt_down = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline uint8_t keyboard_has_data() {
    return inb(0x64) & 0x01;
}

static void wait_for_break(uint8_t make) {
    while (1) {
        if (!keyboard_has_data()) continue;
        uint8_t sc = inb(0x60);
        if ((sc & 0x80) && ((sc & 0x7F) == make)) return;
    }
}

KeyEvent keyboard_getkey() {
    KeyEvent e = {0};
    uint8_t sc;

    while (1) {
        if (!keyboard_has_data()) continue;
        sc = inb(0x60);

        // Modifier keys
        if (sc == 0x1D) { ctrl_down = 1; continue; }
        if (sc == 0x9D) { ctrl_down = 0; continue; }

        if (sc == 0x2A || sc == 0x36) { shift_down = 1; continue; }
        if (sc == 0xAA || sc == 0xB6) { shift_down = 0; continue; }

        if (sc == 0x38) { alt_down = 1; continue; }
        if (sc == 0xB8) { alt_down = 0; continue; }

        // Ignore releases
        if (sc & 0x80) continue;

        e.scancode = sc;
        e.ctrl = ctrl_down;
        e.alt = alt_down;
        e.shift = shift_down;

        // Special keys (arrows, home, end, delete)
        if (sc == 0x48 || sc == 0x50 || sc == 0x4B || sc == 0x4D ||
            sc == 0x47 || sc == 0x4F || sc == 0x53) {
            wait_for_break(sc);
            return e;
        }

        // ASCII conversion
        if (sc < 128)
            e.ascii = scancode_table[sc];

        // Ctrl+letter → control code
        if (ctrl_down && e.ascii >= 'a' && e.ascii <= 'z')
            e.ascii = e.ascii - 'a' + 1;

        if (e.ascii != 0)
            break;
    }

    wait_for_break(sc);
    return e;
}