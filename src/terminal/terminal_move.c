#include "terminal_internal.h"

void terminal_move(const char* oldpath, const char* newpath) {
    char olddir[128], oldbase[32];
    char newdir[128], newbase[32];

    split_path_dir_base(oldpath, olddir, oldbase);
    split_path_dir_base(newpath, newdir, newbase);

    uint32_t old_dir_idx, new_dir_idx;

    if (olddir[0] == 0)
        old_dir_idx = current_directory;
    else if (resolve_path(olddir, &old_dir_idx) != 0) {
        screen_print("mv: invalid source path\n", 0x0F);
        return;
    }

    if (newdir[0] == 0)
        new_dir_idx = current_directory;
    else if (resolve_path(newdir, &new_dir_idx) != 0) {
        screen_print("mv: invalid destination path\n", 0x0F);
        return;
    }

    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    uint32_t src_idx;
    const FsEntry* src = find_in_dir(old_dir_idx, oldbase, &src_idx);
    if (!src) {
        screen_print("mv: source not found\n", 0x0F);
        return;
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