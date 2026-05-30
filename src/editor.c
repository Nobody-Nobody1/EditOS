// editor.c - Nano-style full-screen editor for EditOS
#include "editor.h"
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"
#include <string.h>

#define EDITOR_BUF_SIZE 4096

static char edit_buffer[EDITOR_BUF_SIZE];
static uint32_t edit_len = 0;

// ---------------------------------------------------------
// Draw editor screen
// ---------------------------------------------------------
static void editor_draw(const char* filename) {
    screen_clear(0x0F);

    screen_print("EditOS nano-style editor - ", 0x0F);
    screen_print(filename, 0x0F);
    screen_print("\n\n", 0x0F);

    for (uint32_t i = 0; i < edit_len; i++) {
        char c = edit_buffer[i];
        if (c == '\n')
            screen_print("\n", 0x0F);
        else
            screen_putc(c, 0x0F);
    }

    screen_print("\n\n", 0x0F);
    screen_print("[Ctrl+S] Save   [Ctrl+X] Exit\n", 0x0F);
}

// ---------------------------------------------------------
// Load file into buffer
// ---------------------------------------------------------
static void editor_load(const char* filename) {
    edit_len = 0;
    uint32_t size = 0;

    if (filesystem_read_file(filename, edit_buffer, EDITOR_BUF_SIZE, &size) == 0) {
        edit_len = size;
    }
}

// ---------------------------------------------------------
// Save buffer to file
// ---------------------------------------------------------
static void editor_save(const char* filename) {
    // Null-terminate for safety (not required, but nice)
    if (edit_len < EDITOR_BUF_SIZE)
        edit_buffer[edit_len] = '\0';

    // Write the actual bytes to disk
    filesystem_write_file(filename, edit_buffer, edit_len);
}

// ---------------------------------------------------------
// Main editor loop
// ---------------------------------------------------------
int editor_open(const char* filename) {
    editor_load(filename);
    editor_draw(filename);

    while (1) {
    KeyEvent k = keyboard_getkey();
    char c = k.ascii;

    // Ctrl+S
    if ((unsigned char)c == 19) {
        editor_save(filename);
        editor_draw(filename);
        screen_print("\nSaved.\n", 0x0F);
        continue;
    }

    // Ctrl+X
    if ((unsigned char)c == 24) {
        screen_clear(0x0F);
        return 0;
    }

    // Backspace
    if (c == '\b') {
        if (edit_len > 0) {
            edit_len--;
            editor_draw(filename);
        }
        continue;
    }

    // Regular character
    if (c >= 32 || c == '\n' || c == '\t') {
        if (edit_len < EDITOR_BUF_SIZE - 1) {
            edit_buffer[edit_len++] = c;
            editor_draw(filename);
        }
    }
}
}