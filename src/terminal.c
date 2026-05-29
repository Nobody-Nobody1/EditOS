#include "terminal.h"
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"
#include "string.h"
#include <stddef.h>

static char input_buffer[256];
static char current_path[128] = "";   // printable path


// ---------------------------------------------------------
// Split command into cmd + arg1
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
    while (*input && *input != ' ' && i < 127)
        arg1[i++] = *input++;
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
                screen_backspace();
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
// Helper: find entry inside a specific directory
// ---------------------------------------------------------
const FsEntry* find_in_dir(uint32_t parent, const char* name, uint32_t* out_index) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != parent) continue;
        if (strcmp(entries[i].name, name) == 0) {
            if (out_index) *out_index = i;
            return &entries[i];
        }
    }
    return NULL;
}


// ---------------------------------------------------------
// Helper: parse a path like "a/b/c"
// ---------------------------------------------------------
int resolve_path(const char* path, uint32_t* out_index) {
    if (!path || !out_index) return -1;

    uint32_t dir = current_directory;

    // absolute path
    if (path[0] == '/') {
        dir = 0; // root
        path++;
    }

    char temp[128];
    strncpy(temp, path, sizeof(temp)-1);
    temp[sizeof(temp)-1] = 0;

    char* token = strtok(temp, "/");
    while (token) {
        if (strcmp(token, ".") == 0) {
            // stay
        }
        else if (strcmp(token, "..") == 0) {
            if (dir != 0) {
                uint32_t count;
                FsEntry* entries = filesystem_get_entries(&count);
                dir = entries[dir].parent_index;
            }
        }
        else {
            uint32_t idx;
            const FsEntry* e = find_in_dir(dir, token, &idx);
            if (!e || e->flags != FS_FLAG_DIR)
                return -1;
            dir = idx;
        }
        token = strtok(NULL, "/");
    }

    *out_index = dir;
    return 0;
}


// ---------------------------------------------------------
// Recursive tree printer
// ---------------------------------------------------------
void print_tree(uint32_t dir, int depth) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != dir) continue;

        for (int d = 0; d < depth; d++)
            screen_print("  ", 0x0F);

        if (entries[i].flags == FS_FLAG_DIR)
            screen_print("[DIR] ", 0x0F);

        screen_print(entries[i].name, 0x0F);
        screen_print("\n", 0x0F);

        if (entries[i].flags == FS_FLAG_DIR)
            print_tree(i, depth + 1);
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
            screen_print("  tree\n", 0x0F);
            screen_print("  mkdir <name>\n", 0x0F);
            screen_print("  cd <path>\n", 0x0F);
            screen_print("  pwd\n", 0x0F);
            screen_print("  touch <file>\n", 0x0F);
            screen_print("  mv <old> <new>\n", 0x0F);
            screen_print("  cat <file>\n", 0x0F);
            screen_print("  create <file> <text>\n", 0x0F);
            screen_print("  rm <file>\n", 0x0F);
        }

        else if (strcmp(cmd, "pwd") == 0) {
            screen_print("/", 0x0F);
            screen_print(current_path, 0x0F);
            screen_print("\n", 0x0F);
        }

        else if (strcmp(cmd, "ls") == 0) {
            uint32_t count;
            FsEntry* entries = filesystem_get_entries(&count);

            for (uint32_t i = 0; i < count; i++) {
                if (entries[i].flags == 0) continue;
                if (entries[i].parent_index != current_directory) continue;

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

        else if (strcmp(cmd, "tree") == 0) {
            print_tree(current_directory, 0);
        }

        else if (strcmp(cmd, "mkdir") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: mkdir <name>\n", 0x0F);
            } else {
                if (filesystem_mkdir(arg1) == 0)
                    screen_print("Directory created.\n", 0x0F);
                else
                    screen_print("Failed.\n", 0x0F);
            }
        }

        else if (strcmp(cmd, "cd") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: cd <path>\n", 0x0F);
            } else {
                uint32_t newdir;
                if (resolve_path(arg1, &newdir) == 0) {
                    current_directory = newdir;
                    // TODO: rebuild current_path string
                    screen_print("Directory changed.\n", 0x0F);
                } else {
                    screen_print("Invalid path.\n", 0x0F);
                }
            }
        }

        else if (strcmp(cmd, "touch") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: touch <file>\n", 0x0F);
            } else {
                if (filesystem_create(arg1, "") == 0)
                    screen_print("File created.\n", 0x0F);
                else
                    screen_print("Failed.\n", 0x0F);
            }
        }

        else if (strcmp(cmd, "mv") == 0) {
            char* space = strchr(input_buffer, ' ');
            if (!space) {
                screen_print("Usage: mv <old> <new>\n", 0x0F);
                continue;
            }

            char* second = strchr(space + 1, ' ');
            if (!second) {
                screen_print("Usage: mv <old> <new>\n", 0x0F);
                continue;
            }

            *second = 0;
            char* oldname = space + 1;
            char* newname = second + 1;

            if (filesystem_rename(oldname, newname) == 0)
                screen_print("Renamed.\n", 0x0F);
            else
                screen_print("Rename failed.\n", 0x0F);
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

            text++;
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
                screen_print("Failed.\n", 0x0F);
        }

        else if (strcmp(cmd, "rm") == 0) {
            if (arg1[0] == 0) {
                screen_print("Usage: rm <file>\n", 0x0F);
            } else {
                if (filesystem_delete(arg1) == 0)
                    screen_print("File removed.\n", 0x0F);
                else
                    screen_print("Failed.\n", 0x0F);
            }
        }

        else if (cmd[0] != 0) {
            screen_print("Unknown command.\n", 0x0F);
        }
    }
}