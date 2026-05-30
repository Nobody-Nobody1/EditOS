#include "terminal_internal.h"

void print_tree(uint32_t dir, int depth) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != dir) continue;

        for (int d = 0; d < depth; d++)
            screen_print("  ", 0x0F);

        if (entries[i].flags == FS_FLAG_DIR) {
            screen_print("[DIR] ", 0x0F);
            screen_print(entries[i].name, 0x0F);
            screen_print("\n", 0x0F);
            print_tree(i, depth + 1);
        } else {
            screen_print(entries[i].name, 0x0F);
            screen_print("\n", 0x0F);
        }
    }
}