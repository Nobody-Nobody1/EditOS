#include <string.h>
#include <stdint.h>
#include "terminal.h"
#include "screen.h"
#include "filesystem.h"
#include "keyboard.h"

#define CAT_BUFFER_SIZE 4096

// -------------------------
// Forward declarations
// -------------------------
static void cmd_help(void);
static void cmd_ls(void);
static void cmd_cat(const char* name);
static void cmd_create(const char* args);
static void cmd_rm(const char* name);

// -------------------------
// Terminal init
// -------------------------
void terminal_init(void) {
    screen_print("EditOS terminal ready. Type 'help'.\n", 0x0F);
}

// -------------------------
// Sanitized readline
// -------------------------
void terminal_readline(char* buffer, int max) {
    for (int k = 0; k < max; k++)
        buffer[k] = '\0';

    int i = 0;

    while (1) {
        char c = keyboard_getchar();

        if (c == '\r' || c == '\n') {
            screen_putc('\n', 0x0F);
            break;
        }

        if (i < max - 1) {
            buffer[i++] = c;
            screen_putc(c, 0x0F);
        }
    }

    buffer[i] = '\0';

    while (i > 0 && (buffer[i - 1] == ' ' || buffer[i - 1] == '\t'))
        buffer[--i] = '\0';

    int start = 0;
    while (buffer[start] == ' ' || buffer[start] == '\t')
        start++;

    if (start > 0)
        memmove(buffer, buffer + start, strlen(buffer + start) + 1);
}

// -------------------------
// Print unsigned integer
// -------------------------
void terminal_print_uint(uint32_t n) {
    char buf[12];
    int i = 0;

    if (n == 0) {
        screen_putc('0', 0x0F);
        return;
    }

    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }

    while (i--) {
        screen_putc(buf[i], 0x0F);
    }
}

// -------------------------
// Main terminal loop
// -------------------------
void terminal_run(void) {
    char line[128];

    while (1) {
        screen_print("> ", 0x0F);

        terminal_readline(line, sizeof(line));

        if (line[0] == '\0')
            continue;

        if (strcmp(line, "help") == 0) {
            cmd_help();

        } else if (strcmp(line, "ls") == 0) {
            cmd_ls();

        } else if (strncmp(line, "cat ", 4) == 0) {
            cmd_cat(line + 4);

        } else if (strncmp(line, "create ", 7) == 0) {
            cmd_create(line + 7);

        } else if (strncmp(line, "rm ", 3) == 0) {
            cmd_rm(line + 3);

        

        } else {
            screen_print("Unknown command. Type 'help'.\n", 0x0F);
        }
    }
}

// -------------------------
// Commands
// -------------------------
static void cmd_help(void) {
    screen_print("Commands:\n", 0x0F);
    screen_print("  help        - show this help\n", 0x0F);
    screen_print("  ls          - list files\n", 0x0F);
    screen_print("  cat <file>  - show file contents\n", 0x0F);
    screen_print("  create <file> <content> - create file and write contents\n", 0x0F);
    screen_print("  rm <file>   - delete a file\n", 0x0F);
}

static void cmd_ls(void) {
    uint32_t count = 0;
    const FsEntry* entries = filesystem_get_entries(&count);

    if (!entries) {
        screen_print("Filesystem not initialized.\n", 0x0F);
        return;
    }

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0)
            continue;

        char name[33];
        memcpy(name, entries[i].name, 32);
        name[32] = '\0';

        screen_print(name, 0x0F);
        screen_print("  (", 0x0F);
        terminal_print_uint(entries[i].size_bytes);
        screen_print(" bytes)\n", 0x0F);
    }
}

static void cmd_cat(const char* name) {
    if (*name == '\0') {
        screen_print("Usage: cat <filename>\n", 0x0F);
        return;
    }

    static uint8_t buffer[CAT_BUFFER_SIZE];
    uint32_t size = 0;

    int res = filesystem_read_file(name, buffer, CAT_BUFFER_SIZE, &size);
    if (res == -1) {
        screen_print("File not found.\n", 0x0F);
        return;
    }

    for (uint32_t i = 0; i < size; i++) {
        char c = (char)buffer[i];
        if (c == '\0') break;
        screen_putc(c, 0x0F);
    }
    screen_putc('\n', 0x0F);
}

static void cmd_create(const char* args) {
    if (*args == '\0') {
        screen_print("Usage: create <filename> <text>\n", 0x0F);
        return;
    }

    char name[33];
    char text[256];

    int i = 0;
    while (*args && *args != ' ' && i < 32)
        name[i++] = *args++;
    name[i] = '\0';

    if (*args == ' ')
        args++;

    strncpy(text, args, 255);
    text[255] = '\0';

    int res = filesystem_create(name, text);
    if (res == 0)
        screen_print("File created.\n", 0x0F);
    else
        screen_print("Failed to create file.\n", 0x0F);
}

// -------------------------
// NEW: rm command
// -------------------------
static void cmd_rm(const char* name) {
    if (*name == '\0') {
        screen_print("Usage: rm <filename>\n", 0x0F);
        return;
    }

    int res = filesystem_delete(name);
    if (res == 0)
        screen_print("File removed.\n", 0x0F);
    else
        screen_print("Failed to remove file.\n", 0x0F);
}