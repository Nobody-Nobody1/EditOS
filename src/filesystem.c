#include "filesystem.h"
#include "string.h"   // for strcmp, memcpy, memset, strlen, memcmp
#include "disk.h"     // disk_read_sectors(), disk_write_sectors()
#include "screen.h"

#define FS_HEADER_LBA     13
#define FS_TABLE_SECTORS  6
#define FS_TABLE_BYTES    (FS_TABLE_SECTORS * 512)

// Max file data buffer we support for create (in bytes)
// 4096 = 8 sectors of 512 bytes
#define FS_CREATE_MAX_DATA 4096

static FsHeader g_header;
static FsEntry  g_entries[EDITFS_MAX_ENTRIES];
static int      g_fs_ready = 0;

// Temp buffers for writes
static uint8_t g_file_buffer[FS_CREATE_MAX_DATA];
static uint8_t g_table_buffer[FS_TABLE_BYTES];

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

    // Read file table into g_entries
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

int filesystem_create(const char* name, const char* text) {
    if (!g_fs_ready)
        return -1;

    // Find free entry
    int index = -1;
    for (uint32_t i = 0; i < g_header.max_entries; i++) {
        if (g_entries[i].flags == 0) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return -2; // no free entries

    uint32_t size    = strlen(text);
    uint32_t sectors = (size + 511) / 512;
    if (sectors == 0)
        sectors = 1;

    // Limit to what our static buffer can handle
    if (sectors * 512 > FS_CREATE_MAX_DATA) {
        // file too large for current simple implementation
        return -3;
    }

    // Find next free LBA by scanning existing entries
    uint32_t next_lba = g_header.data_start_lba;
    for (uint32_t i = 0; i < g_header.max_entries; i++) {
        if (g_entries[i].flags != 0) {
            uint32_t end = g_entries[i].start_lba +
                (g_entries[i].size_bytes + 511) / 512;
            if (end > next_lba)
                next_lba = end;
        }
    }

    // Fill entry
    FsEntry* e = &g_entries[index];
    memset(e, 0, sizeof(FsEntry));

    uint32_t name_len = strlen(name);
    if (name_len > 32) name_len = 32;
    memcpy(e->name, name, name_len);

    e->size_bytes = size;
    e->start_lba  = next_lba;
    e->flags      = 1;

    // Build full file data buffer (multi-sector, zero-padded)
    uint32_t total_bytes = sectors * 512;
    memset(g_file_buffer, 0, total_bytes);
    memcpy(g_file_buffer, text, size);

    // Write file data
    disk_write_sectors(next_lba, sectors, g_file_buffer);

    // Build padded table buffer and write it
    memset(g_table_buffer, 0, FS_TABLE_BYTES);
    memcpy(g_table_buffer, g_entries, g_header.max_entries * sizeof(FsEntry));

    disk_write_sectors(g_header.table_lba, FS_TABLE_SECTORS, g_table_buffer);

    return 0;
}