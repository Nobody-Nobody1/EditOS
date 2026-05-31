#include <stddef.h>
#include "filesystem.h"
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "screen.h"
#include "disk.h"

#define SECTOR_SIZE 512

static FsHeader fs;
static FsEntry  file_table[EDITFS_MAX_ENTRIES];
static uint32_t next_free_sector = 0;
uint32_t current_directory = 0;  // 0 = root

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
        if (file_table[i].flags != 0 &&
            file_table[i].start_lba >= fs.data_start_lba) {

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
    uint32_t fs_header_lba = *((uint32_t*)0x00009000);

    // Load FS header FIRST
    disk_read_sectors(fs_header_lba, 1, &fs);

    if (memcmp(fs.magic, EDITFS_MAGIC, 8) != 0) {
        // was: screen_print("EDITFS: invalid magic\n", 0x0F);
        return;
    }

    // Load file table
    disk_read_sectors(fs.table_lba, EDITFS_TABLE_SECTORS, file_table);

    // Validate table
    bool bad = false;
    for (int i = 0; i < EDITFS_MAX_ENTRIES; i++) {
        if (file_table[i].flags != 0 &&
            file_table[i].flags != FS_FLAG_FILE &&
            file_table[i].flags != FS_FLAG_DIR)
            bad = true;

        if (file_table[i].flags != 0 &&
            file_table[i].start_lba < fs.data_start_lba)
            bad = true;

        if (file_table[i].size_bytes > 1000000)
            bad = true;

        if (file_table[i].flags != 0 &&
            file_table[i].parent_index >= EDITFS_MAX_ENTRIES)
            bad = true;
    }

    // Reset if corrupted
    if (bad) {
        memset(file_table, 0, sizeof(file_table));
        disk_write_sectors(fs.table_lba, EDITFS_TABLE_SECTORS, file_table);
        // was: screen_print("EDITFS: file table reset\n", 0x0F);
    }

    // Compute next free sector
    recompute_next_free();

    // was: screen_print("EDITFS: initialized\n", 0x0F);
}

FsEntry* filesystem_get_entries(uint32_t* out_count) {
    *out_count = EDITFS_MAX_ENTRIES;
    return file_table;
}

void filesystem_write_table(void) {
    disk_write_sectors(fs.table_lba, EDITFS_TABLE_SECTORS, file_table);
}

const FsEntry* filesystem_find(const char* name) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0) continue;
        if (entries[i].parent_index != current_directory) continue;
        if (strcmp(entries[i].name, name) == 0)
            return &entries[i];
    }
    return NULL;
}

int filesystem_read_file(const char* name, void* buffer, uint32_t max_size, uint32_t* out_size) {
    const FsEntry* entry = filesystem_find(name);
    if (!entry)
        return -1;

    if (entry->flags != FS_FLAG_FILE)
        return -1;

    uint32_t size = entry->size_bytes;
    if (size > max_size)
        size = max_size;

    uint32_t sectors = (entry->size_bytes + SECTOR_SIZE - 1) / SECTOR_SIZE;
    disk_read_sectors(entry->start_lba, (uint8_t)sectors, buffer);

    *out_size = size;
    return 0;
}

int filesystem_create(const char* name, const char* text) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    FsEntry* entry = NULL;
    int entry_was_new = 0;

    // 1. Look for an existing file with the same name in the current directory
    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == FS_FLAG_FILE &&
            entries[i].parent_index == current_directory &&
            strcmp(entries[i].name, name) == 0) {

            entry = &entries[i];   // overwrite this file
            break;
        }
    }

    // 2. If not found, allocate a new entry
    if (!entry) {
        entry = find_free_entry();
        if (!entry) {
            // was: screen_print("EDITFS: no free entries\n", 0x0F);
            return -1;
        }

        entry_was_new = 1;

        memset(entry->name, 0, sizeof(entry->name));
        strncpy(entry->name, name, sizeof(entry->name) - 1);

        entry->flags        = FS_FLAG_FILE;
        entry->parent_index = current_directory;

        // Assign new LBA only for NEW files
        entry->start_lba = fs.data_start_lba + next_free_sector;
    }

    // 3. Write file data to disk
    uint32_t size    = (uint32_t)strlen(text);
    uint32_t sectors = (size + SECTOR_SIZE - 1) / SECTOR_SIZE;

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

    // 4. Update metadata
    entry->size_bytes = size;

    // Only advance allocator for NEW files
    if (entry_was_new)
        next_free_sector += sectors;

    filesystem_write_table();
    return 0;
}

int filesystem_delete(const char* name) {
    uint32_t count = 0;
    FsEntry* entries = filesystem_get_entries(&count);

    if (!entries)
        return -1;

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == 0)
            continue;

        if (entries[i].parent_index != current_directory)
            continue;

        if (strcmp(entries[i].name, name) == 0) {

            // if directory, ensure it's empty
            if (entries[i].flags == FS_FLAG_DIR) {
                for (uint32_t j = 0; j < count; j++) {
                    if (entries[j].flags == 0) continue;
                    if (entries[j].parent_index == i)
                        return -1; // non-empty dir
                }
            }

            memset(entries[i].name, 0, sizeof(entries[i].name));
            entries[i].size_bytes = 0;
            entries[i].flags      = 0;
            entries[i].start_lba  = 0;
            entries[i].parent_index = 0;

            filesystem_write_table();
            recompute_next_free();

            return 0;
        }
    }

    return -1;
}

int filesystem_mkdir(const char* name) {
    FsEntry* entry = find_free_entry();
    if (!entry) return -1;

    memset(entry->name, 0, sizeof(entry->name));
    strncpy(entry->name, name, sizeof(entry->name)-1);

    entry->flags        = FS_FLAG_DIR;
    entry->start_lba    = 0;
    entry->size_bytes   = 0;
    entry->parent_index = current_directory;

    filesystem_write_table();
    return 0;
}

int filesystem_is_dir(const char* name) {
    const FsEntry* e = filesystem_find(name);
    if (!e) return 0;
    return (e->flags == FS_FLAG_DIR);
}

int filesystem_rename(const char* oldname, const char* newname) {
    FsEntry* e = (FsEntry*) filesystem_find(oldname);
    if (!e)
        return -1;

    memset(e->name, 0, sizeof(e->name));
    strncpy(e->name, newname, sizeof(e->name) - 1);

    filesystem_write_table();
    return 0;
}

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

int filesystem_delete_entry(uint32_t index) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    if (index >= count) return -1;
    if (entries[index].flags == 0) return -1;

    entries[index].flags = 0;
    entries[index].size_bytes = 0;
    entries[index].parent_index = 0;

    filesystem_write_table();
    return 0;
}

int filesystem_find_dir(uint32_t parent, const char* name) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == FS_FLAG_DIR &&
            entries[i].parent_index == parent &&
            strcmp(entries[i].name, name) == 0) {
            return i;
        }
    }

    return -1;
}

int filesystem_write_file(const char* name, const void* data, uint32_t size) {
    uint32_t count;
    FsEntry* entries = filesystem_get_entries(&count);

    for (uint32_t i = 0; i < count; i++) {
        if (entries[i].flags == FS_FLAG_FILE &&
            entries[i].parent_index == current_directory &&
            strcmp(entries[i].name, name) == 0) {

            entries[i].size_bytes = size;

            uint32_t sectors = (size + 511) / 512;
            if (sectors == 0) sectors = 1;

            for (uint32_t s = 0; s < sectors; s++) {
                uint8_t sector_buf[512];
                memset(sector_buf, 0, 512);

                uint32_t offset = s * 512;
                uint32_t chunk = size - offset;
                if (chunk > 512) chunk = 512;
                if (chunk > 0)
                    memcpy(sector_buf, (uint8_t*)data + offset, chunk);

                disk_write_sectors(entries[i].start_lba + s, 1, sector_buf);
            }

            filesystem_write_table();
            return 0;
        }
    }

    return -1;
}