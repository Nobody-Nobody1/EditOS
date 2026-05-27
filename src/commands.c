
#include <string.h>
#include "commands.h"
#include "screen.h"

void execute_command(const char* input) {

    if (strcmp(input, "help") == 0) {
        screen_print("Commands:\n", 0x0F);
        screen_print("  help\n", 0x0F);
        screen_print("  clear\n", 0x0F);
        screen_print("  echo <text>\n", 0x0F);
        return;
    }

    if (strcmp(input, "clear") == 0) {
        screen_clear(0x0F);
        return;
    }

    if (strncmp(input, "echo ", 5) == 0) {
        screen_print(input + 5, 0x0F);
        screen_put('\n', 0x0F);
        return;
    }
}