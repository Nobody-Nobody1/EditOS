// terminal_core.c
#include "terminal_internal.h"
#include "terminal.h"

char input_buffer[256];
char current_path[128] = "";
uint32_t current_directory = 0;
uint32_t previous_directory = 0;

// safe_strcat, split_command, terminal_readline, resolve_path,
// build_current_path, print_prompt go here

void terminal_init(void) {
    screen_clear(0x0F);
    screen_print("EditOS terminal ready. Type 'help'.\n", 0x0F);
    build_current_path();
}

void terminal_run(void) {
    while (1) {
        print_prompt();
        terminal_readline(input_buffer, sizeof(input_buffer));

        char cmd[64], arg1[128];
        split_command(input_buffer, cmd, arg1);

        terminal_execute_command(cmd, arg1);
    }
}