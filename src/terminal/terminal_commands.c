// terminal_commands.c
#include "terminal_internal.h"

void terminal_execute_command(const char* cmd, const char* arg1) {

    if (strcmp(cmd, "help") == 0) {
        // help text
    }
    else if (strcmp(cmd, "pwd") == 0) {
        // pwd
    }
    else if (strcmp(cmd, "ls") == 0) {
        // ls
    }
    else if (strcmp(cmd, "tree") == 0) {
        print_tree(current_directory, 0);
    }
    else if (strcmp(cmd, "mkdir") == 0) {
        // mkdir
    }
    else if (strcmp(cmd, "cd") == 0) {
        // cd
    }
    else if (strcmp(cmd, "touch") == 0) {
        // touch
    }
    else if (strcmp(cmd, "create") == 0) {
        // create
    }
    else if (strcmp(cmd, "cat") == 0) {
        // cat
    }
    else if (strcmp(cmd, "mv") == 0) {
        // call mv handler
    }
    else if (strcmp(cmd, "rmdir") == 0) {
        // call rmdir handler
    }
    else if (strcmp(cmd, "rm") == 0) {
        // call rm handler
    }
    else if (strcmp(cmd, "edit") == 0) {
        editor_open(arg1);
    }
    else if (cmd[0] != 0) {
        screen_print("Unknown command.\n", 0x0F);
    }
}