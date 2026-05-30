#include "terminal_internal.h"
#include "terminal.h"

char input_buffer[256];
char current_path[128] = "";
extern uint32_t current_directory;   // defined in filesystem.c
uint32_t previous_directory = 0;

// ---------------------------------------------------------
// Safe string append
// ---------------------------------------------------------
static void safe_strcat(char* dst, const char* src, int max) {
    int d = strlen(dst);
    int s = 0;
    while (src[s] && d < max - 1) {
        dst[d++] = src[s++];
    }
    dst[d] = 0;
}

// ---------------------------------------------------------
// split command into cmd + arg
// ---------------------------------------------------------
void split_command(const char* input, char* cmd, char* arg1) {
    cmd[0] = 0;
    arg1[0] = 0;

    while (*input == ' ') input++;

    int i = 0;
    while (*input && *input != ' ' && i < 63)
        cmd[i++] = *input++;
    cmd[i] = 0;

    while (*input == ' ') input++;

    i = 0;
    while (*input && i < 127)
        arg1[i++] = *input++;
    arg1[i] = 0;
}

// ---------------------------------------------------------
// Read a line from keyboard
// ---------------------------------------------------------
// terminal_input.c (or wherever you define terminal_readline)
#include <stdint.h>
#include "screen.h"
#include "keyboard.h"

#define LINE_MAX    256
#define HISTORY_MAX 16

static char history[HISTORY_MAX][LINE_MAX];
static int history_count = 0;
static int history_index = -1;

void terminal_readline(char* out, int max_len) {
    char buf[LINE_MAX];
    int len = 0;
    int cursor = 0;

    if (max_len > LINE_MAX)
        max_len = LINE_MAX;

    int start_x = screen_get_x();
    int start_y = screen_get_y();

    history_index = history_count; // position after last entry

    while (1) {
        KeyEvent e = keyboard_getkey();

        // ENTER
        if (e.ascii == '\n') {
            screen_putc('\n', 0x0F);
            break;
        }

        // BACKSPACE
        if (e.ascii == '\b') {
            if (cursor > 0) {
                // shift left
                for (int i = cursor - 1; i < len - 1; i++)
                    buf[i] = buf[i + 1];
                len--;
                cursor--;

                // redraw line
                screen_set_cursor(start_x, start_y);
                for (int i = 0; i < len; i++)
                    screen_putc(buf[i], 0x0F);
                // clear tail
                screen_putc(' ', 0x0F);
                // restore cursor
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }

        // LEFT / RIGHT
        if (e.scancode == 0x4B) { // left
            if (cursor > 0) {
                cursor--;
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }
        if (e.scancode == 0x4D) { // right
            if (cursor < len) {
                cursor++;
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }

        // HOME / END
        if (e.scancode == 0x47) { // home
            cursor = 0;
            screen_set_cursor(start_x, start_y);
            continue;
        }
        if (e.scancode == 0x4F) { // end
            cursor = len;
            screen_set_cursor(start_x + cursor, start_y);
            continue;
        }

        // DELETE
        if (e.scancode == 0x53) { // delete
            if (cursor < len) {
                for (int i = cursor; i < len - 1; i++)
                    buf[i] = buf[i + 1];
                len--;

                screen_set_cursor(start_x, start_y);
                for (int i = 0; i < len; i++)
                    screen_putc(buf[i], 0x0F);
                screen_putc(' ', 0x0F);
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }

        // HISTORY UP / DOWN
        if (e.scancode == 0x48) { // up
            if (history_count > 0 && history_index > 0) {
                history_index--;
                // load history line
                for (int i = 0; i < LINE_MAX; i++)
                    buf[i] = history[history_index][i];
                buf[LINE_MAX - 1] = 0;

                // compute new len
                len = 0;
                while (len < LINE_MAX && buf[len])
                    len++;
                cursor = len;

                // redraw
                screen_set_cursor(start_x, start_y);
                for (int i = 0; i < len; i++)
                    screen_putc(buf[i], 0x0F);
                // clear tail
                screen_putc(' ', 0x0F);
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }
        if (e.scancode == 0x50) { // down
            if (history_index < history_count) {
                history_index++;
                if (history_index == history_count) {
                    // clear line
                    len = 0;
                    cursor = 0;
                    screen_set_cursor(start_x, start_y);
                    screen_putc(' ', 0x0F); // clear first char
                    screen_set_cursor(start_x, start_y);
                    continue;
                }

                for (int i = 0; i < LINE_MAX; i++)
                    buf[i] = history[history_index][i];
                buf[LINE_MAX - 1] = 0;

                len = 0;
                while (len < LINE_MAX && buf[len])
                    len++;
                cursor = len;

                screen_set_cursor(start_x, start_y);
                for (int i = 0; i < len; i++)
                    screen_putc(buf[i], 0x0F);
                screen_putc(' ', 0x0F);
                screen_set_cursor(start_x + cursor, start_y);
            }
            continue;
        }

        // NORMAL PRINTABLE CHAR
        if (e.ascii >= 32 && e.ascii <= 126) {
            if (len >= max_len - 1)
                continue;

            // insert at cursor
            for (int i = len; i > cursor; i--)
                buf[i] = buf[i - 1];
            buf[cursor] = e.ascii;
            len++;
            cursor++;

            // redraw from cursor-1
            screen_set_cursor(start_x, start_y);
            for (int i = 0; i < len; i++)
                screen_putc(buf[i], 0x0F);
            screen_set_cursor(start_x + cursor, start_y);
        }
    }

    // null‑terminate and copy out
    if (len >= max_len)
        len = max_len - 1;
    buf[len] = 0;

    for (int i = 0; i <= len; i++)
        out[i] = buf[i];

    // add to history if non‑empty
    if (len > 0) {
        if (history_count < HISTORY_MAX)
            history_count++;
        // shift up if full
        for (int i = HISTORY_MAX - 1; i > 0; i--)
            for (int j = 0; j < LINE_MAX; j++)
                history[i - 1][j] = history[i - 2][j];

        // store latest at end
        for (int i = 0; i < LINE_MAX; i++)
            history[history_count - 1][i] = 0;
        for (int i = 0; i < len && i < LINE_MAX - 1; i++)
            history[history_count - 1][i] = buf[i];
    }
}

// ---------------------------------------------------------
// Resolve path to directory index
// ---------------------------------------------------------
int resolve_path(const char* path, uint32_t* out_index) {
    if (!path || !out_index) return -1;

    uint32_t dir = current_directory;

    if (path[0] == '/') {
        dir = 0;
        path++;
    }

    char temp[128];
    strncpy(temp, path, 127);
    temp[127] = 0;

    char* p = temp;

    while (*p) {
        while (*p == '/') p++;
        if (*p == 0) break;

        char token[32];
        int ti = 0;

        while (*p && *p != '/' && ti < 31)
            token[ti++] = *p++;
        token[ti] = 0;

        if (strcmp(token, ".") == 0)
            continue;

        if (strcmp(token, "..") == 0) {
            if (dir != 0) {
                uint32_t count;
                FsEntry* entries = filesystem_get_entries(&count);
                dir = entries[dir].parent_index;
            }
            continue;
        }

        uint32_t idx;
        const FsEntry* e = find_in_dir(dir, token, &idx);
        if (!e || e->flags != FS_FLAG_DIR)
            return -1;

        dir = idx;
    }

    *out_index = dir;
    return 0;
}

// ---------------------------------------------------------
// Build printable path
// ---------------------------------------------------------
void build_current_path(void) {
    if (current_directory == 0) {
        current_path[0] = 0;
        return;
    }

    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    const char* stack[64];
    int sp = 0;

    uint32_t idx = current_directory;

    while (idx != 0 && idx < count && sp < 64) {
        stack[sp++] = entries[idx].name;
        idx = entries[idx].parent_index;
    }

    current_path[0] = 0;

    for (int i = sp - 1; i >= 0; i--) {
        safe_strcat(current_path, stack[i], sizeof(current_path));
        if (i > 0)
            safe_strcat(current_path, "/", sizeof(current_path));
    }
}

// ---------------------------------------------------------
// Prompt
// ---------------------------------------------------------
void print_prompt(void) {
    screen_print("/", 0x0F);
    screen_print(current_path, 0x0F);
    screen_print("> ", 0x0F);
}

// ---------------------------------------------------------
// Init
// ---------------------------------------------------------
void terminal_init(void) {
    screen_clear(0x0F);
    screen_print("EditOS terminal ready. Type 'help'.\n", 0x0F);
    build_current_path();
}

// ---------------------------------------------------------
// Main loop
// ---------------------------------------------------------
void terminal_run(void) {
    char input_buffer[256];

    while (1) {
        print_prompt();
        terminal_readline(input_buffer, sizeof(input_buffer));
        terminal_execute_command(input_buffer);
    }
}