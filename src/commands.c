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
}