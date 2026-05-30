#include <stddef.h>
#include <string.h>
#include "terminal_internal.h"
#include "filesystem.h"
#include "screen.h"
#include "editor.h"

// ------------------------------------------------------------
// Parse command into cmd, arg1, arg2
// ------------------------------------------------------------

int cmd_cat(const char* name) {
    char buf[1024];
    uint32_t size = 0;

    int res = filesystem_read_file(name, buf, sizeof(buf), &size);
    if (res != 0) {
        screen_print("cat: cannot open file\n", 0x0F);
        return -1;
    }

    for (uint32_t i = 0; i < size; i++)
        screen_putc(buf[i], 0x0F);

    screen_putc('\n', 0x0F);
    return 0;
}

void parse_command(const char* line, char* cmd, char* arg1, char* arg2) {
    cmd[0] = arg1[0] = arg2[0] = 0;

    int i = 0, j = 0;

    // Parse command
    while (line[i] == ' ') i++;
    while (line[i] && line[i] != ' ') cmd[j++] = line[i++];
    cmd[j] = 0;

    // Parse arg1
    while (line[i] == ' ') i++;
    j = 0;
    while (line[i] && line[i] != ' ') arg1[j++] = line[i++];
    arg1[j] = 0;

    // Parse arg2
    while (line[i] == ' ') i++;
    j = 0;
    while (line[i]) arg2[j++] = line[i++];
    arg2[j] = 0;
}

// ------------------------------------------------------------
// Main command executor
// ------------------------------------------------------------
void terminal_execute_command(const char* line) {
    char cmd[32], arg1[128], arg2[128];
    parse_command(line, cmd, arg1, arg2);

    // --------------------------------------------------------
    // help
    // --------------------------------------------------------
    if (!strcmp(cmd, "help")) {
        screen_print("Available commands:\n", 0x0F);
        screen_print("  help        - Show this help message\n", 0x0F);
        screen_print("  ls          - List files in current directory\n", 0x0F);
        screen_print("  cat <file>  - Print file contents\n", 0x0F);
        screen_print("  touch <file> - Create empty file\n", 0x0F);
        screen_print("  rm <file>   - Delete file\n", 0x0F);
        screen_print("  edit <file> - Open file in editor\n", 0x0F);
        screen_print("  create <file> <text> - Create file with text\n", 0x0F);
        screen_print("  mv <old> <new> - Rename file\n", 0x0F);
        screen_print("  cd <dir>    - Change directory\n", 0x0F);
        screen_print("  tree        - Show directory tree\n", 0x0F);
        return;
    }

    // --------------------------------------------------------
    // ls
    // --------------------------------------------------------
    if (!strcmp(cmd, "ls")) {
        uint32_t count;
        FsEntry* entries = filesystem_get_entries(&count);

        for (uint32_t i = 0; i < count; i++) {
            if (entries[i].flags != 0 &&
                entries[i].parent_index == current_directory) {

                screen_print(entries[i].name, 0x0F);
                screen_print(" (", 0x0F);
                screen_print_uint(entries[i].size_bytes);
                screen_print(" bytes)\n", 0x0F);
            }
        }
        return;
    }

    // --------------------------------------------------------
    // touch
    // --------------------------------------------------------
    if (!strcmp(cmd, "touch")) {
        uint32_t idx;
        const FsEntry* e = find_in_dir(current_directory, arg1, &idx);

        if (e) {
            screen_print("File exists.\n", 0x0F);
            return;
        }

        filesystem_create(arg1, "");
        screen_print("File created.\n", 0x0F);
        return;
    }

    // --------------------------------------------------------
    // cat
    // --------------------------------------------------------
    if (!strcmp(cmd, "cat")) {
        if (!arg1[0]) {
            screen_print("Usage: cat <file>\n", 0x0F);
            return;
        }
    cmd_cat(arg1);
    return;
    }

    // --------------------------------------------------------
    // rm
    // --------------------------------------------------------
    if (!strcmp(cmd, "rm")) {
        uint32_t idx;
        const FsEntry* e = find_in_dir(current_directory, arg1, &idx);

        if (!e) {
            screen_print("Not found.\n", 0x0F);
            return;
        }

        filesystem_delete(arg1);
        screen_print("Deleted.\n", 0x0F);
        return;
    }

    // --------------------------------------------------------
    // mv
    // --------------------------------------------------------
    if (!strcmp(cmd, "mv")) {
        if (!arg1[0] || !arg2[0]) {
            screen_print("Usage: mv <old> <new>\n", 0x0F);
            return;
        }

        if (filesystem_rename(arg1, arg2) == 0)
            screen_print("Renamed.\n", 0x0F);
        else
            screen_print("Rename failed.\n", 0x0F);

        return;
    }

    // --------------------------------------------------------
    // cd
    // --------------------------------------------------------
    if (!strcmp(cmd, "cd")) {
        if (!arg1[0]) {
            screen_print("Usage: cd <dir>\n", 0x0F);
            return;
        }

        // parent directory
        if (!strcmp(arg1, "..")) {
            if (current_directory != 0) {
                FsEntry* entries = filesystem_get_entries(NULL);
                current_directory = entries[current_directory].parent_index;
            }
            return;
        }

        int idx = filesystem_find_dir(current_directory, arg1);
        if (idx < 0) {
            screen_print("Not a directory.\n", 0x0F);
            return;
        }

        current_directory = idx;
        return;
    }

    // --------------------------------------------------------
    // tree
    // --------------------------------------------------------
    if (!strcmp(cmd, "tree")) {
        print_tree(current_directory, 0);
        return;
    }

    // --------------------------------------------------------
    // edit
    // --------------------------------------------------------
    if (!strcmp(cmd, "edit")) {
        uint32_t idx;
        const FsEntry* e = find_in_dir(current_directory, arg1, &idx);

        if (!e) {
            filesystem_create(arg1, "");
        }

        editor_open(arg1);
        return;
    }

    // --------------------------------------------------------
    // create
    // --------------------------------------------------------
    if (!strcmp(cmd, "create")) {
        if (!arg1[0] || !arg2[0]) {
            screen_print("Usage: create <file> <text>\n", 0x0F);
            return;
        }

        uint32_t idx;
        const FsEntry* e = find_in_dir(current_directory, arg1, &idx);

        if (e) {
            screen_print("File exists.\n", 0x0F);
            return;
        }

        filesystem_create(arg1, arg2);
        screen_print("Created.\n", 0x0F);
        return;
    }

    // --------------------------------------------------------
    // fallback
    // --------------------------------------------------------
    if (cmd[0]) {
        screen_print("Unknown command.\n", 0x0F);
    }
}