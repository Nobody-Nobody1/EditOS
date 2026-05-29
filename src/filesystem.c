#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "screen.h"
#include "disk.h"
#include "filesystem.h"

#define SECTOR_SIZE 512

static FsHeader fs;
static FsEntry  file_table[EDITFS_MAX_ENTRIES];
static uint32_t next_free_sector = 0;

// ----------------- helpers -----------------

static FsEntry* find_free_entry(void) {
    for (int i = 0; i < EDITFS_MAX_ENTRIES; i++) {
        if (file_table[i].flags == 0) {
            return &file_table[i];
        }
    }
    return NULL;
}

static void recompute_next_free(void) {
    uint32_t max_end = fs.data_start_lba;

    for (int i = 0; i < EDITFS_MAX_ENTRIES; i++) {
        if (file_table[i].flags != 0) {
            uint32_t start   = file_table[i].start_lba;
            uint32_t size    = file_table[i].size_bytes;
            uint32_t sectors = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;
            uint32_t end     = start + sectors;

            if (end > max_end)
                max_end = end;
        }
    }

    next_free_sector = max_end - fs.data_start_lba;
}

// ----------------- API -----------------

void filesystem_init(void) {
    // Read header
    disk_read_sectors(FS_HEADER_LBA, 1, &fs);

    if (memcmp(fs.magic, EDITFS_MAGIC, 8) != 0) {
        screen_print("EDITFS: invalid magic\n", 0x0F);
        return;
    }

    // Read file table (fixed 6 sectors = 3072 bytes)
    disk_read_sectors(fs.table_lba, EDITFS_TABLE_SECTORS, file_table);

    // Compute next free sector in data region
    recompute_next_free();

    screen_print("EDITFS: initialized\n", 0x0F);
}

const FsEntry* filesystem_find(const char* name) {
    for (int i = 0; i < EDITFS_MAX_ENTRIES; i++) {
        if (file_table[i].flags != 0 &&
            strcmp(file_table[i].name, name) == 0) {
            return &file_table[i];
        }
    }
    return NULL;
}

int filesystem_read_file(const char* name, void* buffer, uint32_t max_size, uint32_t* out_size) {
    const FsEntry* entry = filesystem_find(name);
    if (!entry)
        return -1;

    uint32_t size = entry->size_bytes;
    if (size > max_size)
        size = max_size;

    uint32_t sectors = (entry->size_bytes + SECTOR_SIZE - 1) / SECTOR_SIZE;
    disk_read_sectors(entry->start_lba, (uint8_t)sectors, buffer);

    *out_size = size;
    return 0;
}

const FsEntry* filesystem_get_entries(uint32_t* out_count) {
    *out_count = EDITFS_MAX_ENTRIES;
    return file_table;
}

int filesystem_create(const char* name, const char* text) {
    FsEntry* entry = find_free_entry();
    if (!entry) {
        screen_print("EDITFS: no free entries\n", 0x0F);
        return -1;
    }

    uint32_t size    = (uint32_t)strlen(text);
    uint32_t sectors = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;

    entry->start_lba  = fs.data_start_lba + next_free_sector;
    entry->size_bytes = size;
    entry->flags      = 1;

    memset(entry->name, 0, sizeof(entry->name));
    strncpy(entry->name, name, sizeof(entry->name) - 1);

    // Write file data sector by sector
    const uint8_t* src = (const uint8_t*)text;
    uint32_t remaining = size;

    for (uint32_t s = 0; s < sectors; s++) {
        uint8_t sector_buf[SECTOR_SIZE];
        memset(sector_buf, 0, SECTOR_SIZE);

        uint32_t chunk = remaining > SECTOR_SIZE ? SECTOR_SIZE : remaining;
        if (chunk > 0) {
            memcpy(sector_buf, src, chunk);
            src       += chunk;
            remaining -= chunk;
        }

        disk_write_sectors(entry->start_lba + s, 1, sector_buf);
    }

    next_free_sector += sectors;

    // Write updated file table back to disk
    disk_write_sectors(fs.table_lba, EDITFS_TABLE_SECTORS, file_table);
    
    return 0;
}