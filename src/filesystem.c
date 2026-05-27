#include "filesystem.h"
#include "string.h"   // for strcmp, etc.
#include "disk.h"     // provides disk_read_sectors()
#include "screen.h"

#define FS_HEADER_LBA 41
#define FS_TABLE_SECTORS 6

static FsHeader g_header;
static FsEntry  g_entries[EDITFS_MAX_ENTRIES];
static int      g_fs_ready = 0;

void filesystem_init(void) {
    // Read header
    screen_print("fs: before disk_read\n", 0x0F);
    disk_read_sectors(FS_HEADER_LBA, 1, &g_header);
    screen_print("fs: after disk_read\n", 0x0F);


    if (memcmp(g_header.magic, EDITFS_MAGIC, 8) != 0) {
        g_fs_ready = 0;
        return;
    }

    if (g_header.max_entries > EDITFS_MAX_ENTRIES) {
        g_fs_ready = 0;
        return;
    }

    // Read file table
    disk_read_sectors(g_header.table_lba, FS_TABLE_SECTORS, g_entries);
    g_fs_ready = 1;
}

const FsEntry* filesystem_find(const char* name) {
    if (!g_fs_ready) return 0;

    for (uint32_t i = 0; i < g_header.max_entries; i++) {
        if (g_entries[i].flags == 0)
            continue;

        // names are up to 32 bytes, may not be null-terminated if full
        char entry_name[33];
        memcpy(entry_name, g_entries[i].name, 32);
        entry_name[32] = '\0';

        if (strcmp(entry_name, name) == 0) {
            return &g_entries[i];
        }
    }
    return 0;
}

int filesystem_read_file(const char* name, void* buffer, uint32_t max_size, uint32_t* out_size) {
    const FsEntry* e = filesystem_find(name);
    if (!e) return -1;

    if (e->size_bytes > max_size)
        return -2;

    uint32_t sectors = (e->size_bytes + 511) / 512;
    disk_read_sectors(e->start_lba, sectors, buffer);

    if (out_size) *out_size = e->size_bytes;
    return 0;
}
const FsEntry* filesystem_get_entries(uint32_t* out_count) {
    if (!g_fs_ready) {
        if (out_count) *out_count = 0;
        return 0;
    }

    if (out_count) *out_count = g_header.max_entries;
    return g_entries;
}
