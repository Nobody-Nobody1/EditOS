#include <stdint.h>
#include "screen.h"

static volatile uint16_t* const VGA = (uint16_t*)0xB8000;

void screen_clear(uint8_t color) {
    uint16_t blank = (color << 8) | ' ';
    for (int i = 0; i < 80 * 25; i++)
        VGA[i] = blank;
}

void screen_print(const char* msg, uint8_t color) {
    int i = 0;
    while (msg[i]) {
        VGA[i] = (color << 8) | msg[i];
        i++;
    }
}