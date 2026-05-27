#include <stdint.h>
#include "terminal.h"
#include "screen.h"
#include "keyboard.h"
#include "commands.h"

static char input_buffer[128];
static int input_len = 0;

void terminal_init() {
    screen_print("\nEditOS Terminal Ready\n", 0x0F);
    screen_print("> ", 0x0F);
}

void terminal_run() {
    while (1) {
        char c = keyboard_getchar();

        if (c == 0)
            continue;

        if (c == '\n') {
            input_buffer[input_len] = 0;
            screen_put('\n', 0x0F);

            execute_command(input_buffer);

            input_len = 0;
            screen_print("> ", 0x0F);
            continue;
        }

        if (c == '\b') {
            if (input_len > 0) {
                input_len--;
                screen_put('\b', 0x0F);
            }
            continue;
        }

        if (input_len < sizeof(input_buffer) - 1) {
            input_buffer[input_len++] = c;
            screen_put(c, 0x0F);
        }
    }
}