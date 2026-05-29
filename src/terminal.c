#include "string.h"
#include <stddef.h>

#include "terminal.h"
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"

static char input_buffer[256];


// ---------------------------------------------------------
// Simple command splitter: extracts first word into cmd,
// second word into arg1. Everything else ignored.
// ---------------------------------------------------------
void split_command(const char* input, char* cmd, char* arg1) {
    // Clear outputs
    cmd[0] = 0;
    arg1[0] = 0;

    // Skip leading spaces
    while (*input == ' ') input++;

    // Read command
    int i = 0;
    while (*input && *input != ' ' && i < 63) {
        cmd[i++] = *input++;
    }
    cmd[i] = 0;

    // Skip spaces before arg1
    while (*input == ' ') input++;

    // Read arg1
    i = 0;
    while (*input && *input != ' ' && i < 127) {
        arg1[i++] = *input++;
    }
    arg1[i] = 0;
}


// ---------------------------------------------------------
// Terminal init
// ---------------------------------------------------------
void terminal_init(void) {
    screen_clear(0x0F);
    screen_print("EditOS terminal ready. Type 'help'.\n", 0x0F);
}


// ---------------------------------------------------------
// Read a line from keyboard
// ---------------------------------------------------------
void terminal_readline(char* buffer, int max) {
    int len = 0;

    while (1) {
        char c = keyboard_getchar();

        if (c == '\n') {
            screen_print("\n", 0x0F);
            buffer[len] = 0;
            return;
        }

        if (c == '\b') {
            if (len > 0) {
                len--;
                screen_backspace();   // your screen.c already has this
            }
            continue;
        }

        if (len < max - 1) {
            buffer[len++] = c;
            screen_putc(c, 0x0F);
        }
    }
}


// ---------------------------------------------------------
// Main terminal loop
// ---------------------------------------------------------
void terminal_run(void) {
    while (1) {
        screen_print("> ", 0x0F);
        terminal_readline(input_buffer, sizeof(input_buffer));

        char cmd[64];
        char arg1[128];
        split_command(input_buffer, cmd, arg1);

        // ---------------- Commands ----------------

        if (strcmp(cmd, "help") == 0) {
            screen_print("Commands:\n", 0x0F);
            screen_print("  help\n", 0x0F);
            screen_print("  ls\n", 0x0F);
            screen_print("  cat <file>\n", 0x0F);
            screen_print("  create <file> <text>\n", 0x0F);
            screen_print("  rm <file>\n", 0x0F);
            screen_print("  mkdir <name>\n", 0x0F);
        }

        else if (strcmp(cmd, "ls") == 0) {
            uint32_t count = 0;
            FsEntry* entries = filesystem_get_entries(&count);

            for (uint32_t i = 0; i < count; i++) {
                if (entries[i].flags == 0)
                    continue;

                if (entries[i].flags == FS_FLAG_DIR) {
                    screen_print("[DIR] ", 0x0F);
                    screen_print(entries[i].name, 0x0F);
                    screen_print("\n", 0x0F);
                } else {
                    screen_print(entries[i].name, 0x0F);
                    screen_print(" (", 0x0F);
                    screen_print_uint(entries[i].size_bytes);
                    screen_print(" bytes)\n", 0x0F);
                }
            }
        }

        else if (strcmp(cmd, "mkdir") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: mkdir <name>\n", 0x0F);
            } else {
                if (filesystem_mkdir(arg1) == 0)
                    screen_print("Directory created.\n", 0x0F);
                else
                    screen_print("Failed to create directory.\n", 0x0F);
            }
        }

        else if (strcmp(cmd, "cat") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: cat <file>\n", 0x0F);
            } else {
                char buf[2048];
                uint32_t size = 0;

                if (filesystem_read_file(arg1, buf, sizeof(buf), &size) == 0) {
                    for (uint32_t i = 0; i < size; i++)
                        screen_putc(buf[i], 0x0F);
                    screen_print("\n", 0x0F);
                } else {
                    screen_print("File not found.\n", 0x0F);
                }
            }
        }

        else if (strcmp(cmd, "create") == 0) {
            char* text = strchr(input_buffer, ' ');
            if (!text) {
                screen_print("Usage: create <file> <text>\n", 0x0F);
                continue;
            }

            text++; // skip space
            char* second = strchr(text, ' ');
            if (!second) {
                screen_print("Usage: create <file> <text>\n", 0x0F);
                continue;
            }

            *second = 0;
            char* filename = text;
            char* content = second + 1;

            if (filesystem_create(filename, content) == 0)
                screen_print("File created.\n", 0x0F);
            else
                screen_print("Failed to create file.\n", 0x0F);
        }

        else if (strcmp(cmd, "rm") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: rm <file>\n", 0x0F);
            } else {
                if (filesystem_delete(arg1) == 0)
                    screen_print("File removed.\n", 0x0F);
                else
                    screen_print("Failed to remove file.\n", 0x0F);
            }
        }

        else if (cmd[0] != 0) {
            screen_print("Unknown command.\n", 0x0F);
        }
    }
}