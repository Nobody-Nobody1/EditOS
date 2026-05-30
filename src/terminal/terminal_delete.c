#include "terminal_internal.h"

extern int filesystem_delete_entry(uint32_t index);

int count_files_in_dir(uint32_t dir_index) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);
    int files = 0;

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != dir_index) continue;
        if (entries[i].flags == FS_FLAG_FILE)
            files++;
    }
    return files;
}

void recursive_delete(uint32_t dir_index) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != dir_index) continue;

        if (entries[i].flags == FS_FLAG_DIR) {
            recursive_delete(i);
            filesystem_delete_entry(i);
        } else {
            filesystem_delete_entry(i);
        }
    }
}