#include "commands.h"
#include "screen.h"
#include "string.h"

void execute_command(const char* input) {

    // help
    if (strcmp(input, "help") == 0) {
        screen_print("Available commands:\n", 0x0F);
        screen_print("  help  - show this message\n", 0x0F);
        screen_print("  clear - clear the screen\n", 0x0F);
        screen_print("  echo  - print text\n", 0x0F);
        return;
    }

    // clear
    if (strcmp(input, "clear") == 0) {
        screen_clear(0x0F);
        return;
    }

    // echo <text>
    if (strncmp(input, "echo ", 5) == 0) {
        screen_print(input + 5, 0x0F);
        screen_put('\n', 0x0F);
        return;
    }

    // unknown command
    screen_print("Unknown command. Type 'help'.\n", 0x0F);
}