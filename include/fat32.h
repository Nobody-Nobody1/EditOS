#ifndef FAT32_H
#define FAT32_H

#include <stdint.h>

typedef struct {
    uint32_t lba_start;          // first sector of this partition
    uint32_t sectors_per_cluster;
    uint32_t reserved_sectors;
    uint32_t num_fats;
    uint32_t sectors_per_fat;
    uint32_t root_cluster;
    uint32_t fat_start_lba;
    uint32_t data_start_lba;
} fat32_fs_t;

typedef struct {
    uint8_t  name[11];       // 8.3 name
    uint8_t  attr;
    uint8_t  ntres;
    uint8_t  crt_time_tenth;
    uint16_t crt_time;
    uint16_t crt_date;
    uint16_t lst_acc_date;
    uint16_t fst_clus_hi;
    uint16_t wrt_time;
    uint16_t wrt_date;
    uint16_t fst_clus_lo;
    uint32_t file_size;
} __attribute__((packed)) fat32_dirent_t;

// Initialize from first FAT32 partition in MBR (LBA 0)
// returns 0 on success, -1 on failure
int  fat32_init_from_mbr(fat32_fs_t* fs);

// Read file with 8.3 name in root dir (e.g. "TEST    TXT")
// returns bytes read, or -1 on error
int  fat32_read_file(fat32_fs_t* fs, const char* name83, void* buf, uint32_t max);

int fat32_list_root(fat32_fs_t* fs,
                    void (*cb)(const fat32_dirent_t* ent, void* user),
                    void* user);


#endif