#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

typedef struct {
    uint8_t scancode;
    char ascii;
    int ctrl;
    int alt;
    int shift;
} KeyEvent;

KeyEvent keyboard_getkey(void);

#endif