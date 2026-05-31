#include "editor.h"
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"
#include <string.h>

#define EDITOR_BUF_SIZE 4096

static char edit_buffer[EDITOR_BUF_SIZE];
static uint32_t edit_len = 0;

int editor_open(const char* filename) {
    // Always start with a clean buffer
    memset(edit_buffer, 0, EDITOR_BUF_SIZE);
    edit_len = 0;

    // Load existing file (if any)
    uint32_t size = 0;
    if (filesystem_read_file(filename, edit_buffer, EDITOR_BUF_SIZE, &size) == 0) {
        edit_len = size;
    }

    screen_clear(0x0F);
    screen_print("Simple EditOS editor\n", 0x0F);
    screen_print("Type your text. Press ENTER to save and exit.\n\n", 0x0F);

    // Show existing content
    for (uint32_t i = 0; i < edit_len; i++)
        screen_putc(edit_buffer[i], 0x0F);

    // Input loop
    while (1) {
        KeyEvent k = keyboard_getkey();
        char c = k.ascii;

        // ENTER = save + exit
        if (c == '\n') {
            filesystem_write_file(filename, edit_buffer, edit_len);
            screen_print("\nSaved.\n", 0x0F);
            return 0;
        }

        // Backspace
        if (c == '\b') {
            if (edit_len > 0) {
                edit_len--;
                screen_print("\b \b", 0x0F);
            }
            continue;
        }

        // Normal printable characters
        if (c >= 32 && c < 127) {
            if (edit_len < EDITOR_BUF_SIZE - 1) {
                edit_buffer[edit_len++] = c;
                screen_putc(c, 0x0F);
            }
        }
    }
}