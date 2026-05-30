#pragma once
#include <stdint.h>

#define EDITFS_MAGIC "EDITFS\0\0"
#define EDITFS_MAX_ENTRIES 48
#define EDITFS_ENTRY_SIZE 64

#define FS_FLAG_FILE 1
#define FS_FLAG_DIR  2
#define ROOT_DIR 0


#define EDITFS_TABLE_SECTORS 6

typedef struct {
    char magic[8];
    uint32_t version;
    uint32_t max_entries;
    uint32_t table_lba;
    uint32_t data_start_lba;
} __attribute__((packed)) FsHeader;

typedef struct {
    char name[32];
    uint32_t start_lba;
    uint32_t size_bytes;
    uint8_t flags;
    uint32_t parent_index;
    uint8_t reserved[11];
} __attribute__((packed)) FsEntry;

extern uint32_t current_directory;   // index in file table

void filesystem_init(void);
const FsEntry* filesystem_find(const char* name);
int filesystem_read_file(const char* name, void* buffer, uint32_t max_size, uint32_t* out_size);
FsEntry* filesystem_get_entries(uint32_t* out_count);
int filesystem_create(const char* name, const char* text);
int filesystem_delete(const char* name);
void filesystem_write_table(void);
int filesystem_mkdir(const char* name);
int filesystem_rename(const char* oldname, const char* newname);
int filesystem_is_dir(const char* name);
const FsEntry* find_in_dir(uint32_t parent, const char* name, uint32_t* out_index);
int filesystem_find_dir(uint32_t parent, const char* name);
int filesystem_write_file(const char* name, const void* data, uint32_t size);