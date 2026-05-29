#include "terminal.h"
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"
#include "string.h"
#include <stddef.h>

static char input_buffer[256];
static char current_path[128] = "";   // printable path

// Safe concatenation without libc
void safe_strcat(char* dst, const char* src, int max) {
    int d = strlen(dst);
    int s = 0;

    while (src[s] && d < max - 1) {
        dst[d++] = src[s++];
    }
    dst[d] = 0;
}

// ---------------------------------------------------------
// Split command into cmd + rest (arg1)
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
// Find entry inside a specific directory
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
// Resolve a path like "a/b/c" without strtok()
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

    char* p = temp;

    while (*p) {
        while (*p == '/') p++;
        if (*p == 0) break;

        char token[64];
        int ti = 0;

        while (*p && *p != '/' && ti < 63)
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
// Build current_path from current_directory
// ---------------------------------------------------------
void build_current_path(void) {
    if (current_directory == 0) {
        current_path[0] = 0;
        return;
    }

    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);
    char temp[128];
    temp[0] = 0;

    uint32_t idx = current_directory;

    while (idx != 0 && idx < count) {
        char part[64];
        part[0] = '/';
        part[1] = 0;

        safe_strcat(part, entries[idx].name, sizeof(part));

        char newtemp[128];
        newtemp[0] = 0;

        safe_strcat(newtemp, part, sizeof(newtemp));
        safe_strcat(newtemp, temp, sizeof(newtemp));

        strncpy(temp, newtemp, sizeof(temp)-1);
        temp[sizeof(temp)-1] = 0;

        idx = entries[idx].parent_index;
    }

    if (temp[0] == '/')
        strncpy(current_path, temp + 1, sizeof(current_path)-1);
    else
        strncpy(current_path, temp, sizeof(current_path)-1);

    current_path[sizeof(current_path)-1] = 0;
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
// Split a path into directory part + basename
// e.g. "a/b/c.txt" -> "a/b", "c.txt"
//       "file"     -> "",    "file"
// ---------------------------------------------------------
void split_path_dir_base(const char* path, char* dir, char* base) {
    dir[0] = 0;
    base[0] = 0;

    int len = (int)strlen(path);
    int last_slash = -1;

    for (int i = 0; i < len; i++) {
        if (path[i] == '/')
            last_slash = i;
    }

    if (last_slash == -1) {
        strncpy(base, path, 63);
        base[63] = 0;
        return;
    }

    if (last_slash > 0) {
        int dlen = last_slash;
        if (dlen > 127) dlen = 127;
        for (int i = 0; i < dlen; i++)
            dir[i] = path[i];
        dir[dlen] = 0;
    }

    int bi = 0;
    for (int i = last_slash + 1; i < len && bi < 63; i++)
        base[bi++] = path[i];
    base[bi] = 0;
}


// ---------------------------------------------------------
// Terminal init
// ---------------------------------------------------------
void terminal_init(void) {
    screen_clear(0x0F);
    screen_print("EditOS terminal ready. Type 'help'.\n", 0x0F);
    build_current_path();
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
                    build_current_path();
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
            char* oldpath = space + 1;
            char* newpath = second + 1;

            char olddir[128], oldbase[64];
            char newdir[128], newbase[64];

            split_path_dir_base(oldpath, olddir, oldbase);
            split_path_dir_base(newpath, newdir, newbase);

            uint32_t old_dir_idx, new_dir_idx;

            if (olddir[0] == 0) {
                old_dir_idx = current_directory;
            } else if (resolve_path(olddir, &old_dir_idx) != 0) {
                screen_print("mv: invalid source path\n", 0x0F);
                continue;
            }

            if (newdir[0] == 0) {
                new_dir_idx = current_directory;
            } else if (resolve_path(newdir, &new_dir_idx) != 0) {
                screen_print("mv: invalid destination path\n", 0x0F);
                continue;
            }

            uint32_t count;
            FsEntry* entries = filesystem_get_entries(&count);

            uint32_t src_idx;
            if (!src) {
                screen_print("mv: source not found\n", 0x0F);
                continue;
            }

            if (newbase[0] == 0)
                strncpy(newbase, oldbase, sizeof(newbase)-1);

            FsEntry* e = &entries[src_idx];
            e->parent_index = new_dir_idx;
            memset(e->name, 0, sizeof(e->name));
            strncpy(e->name, newbase, sizeof(e->name)-1);

            filesystem_write_table();
            screen_print("Moved.\n", 0x0F);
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
            char* content  = second + 1;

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