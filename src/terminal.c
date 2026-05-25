#include <stdint.h>
#include "terminal.h"
#include "screen.h"
#include "keyboard.h"

static char input_buffer[128];
static int input_len = 0;

void terminal_init() {
    screen_print("\nEditOS Terminal Ready\n", 0x0F);
    screen_print("> ", 0x0F);
}

void terminal_run() {
    while (1) {
        char c = keyboard_getchar();

        if (c == 0) {
            continue; // ignore invalid or unsupported scancodes
        }

        // Handle Enter key
        if (c == '\n') {
            input_buffer[input_len] = 0; // null-terminate
            screen_put('\n', 0x0F);

            if (input_len > 0) {
                screen_print("You typed: ", 0x0F);
                screen_print(input_buffer, 0x0F);
                screen_put('\n', 0x0F);
            }

            input_len = 0;
            screen_print("> ", 0x0F);
            continue;
        }

        // Handle Backspace
        if (c == '\b') {
            if (input_len > 0) {
                input_len--;
                screen_put('\b', 0x0F); // screen.c handles erasing
            }
            continue;
        }

        // Normal printable character
        if (input_len < sizeof(input_buffer) - 1) {
            input_buffer[input_len++] = c;
            screen_put(c, 0x0F);
        }
    }
}