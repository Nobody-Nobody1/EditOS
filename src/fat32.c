#include <stdint.h>
#include "fat32.h"

// You must provide this somewhere (ATA/BIOS/etc.)
extern int disk_read_sector(uint32_t lba, void* buf);

#pragma pack(push, 1)

typedef struct {
    uint8_t  boot_code[446];
    struct {
        uint8_t  status;
        uint8_t  chs_first[3];
        uint8_t  type;
        uint8_t  chs_last[3];
        uint32_t lba_first;
        uint32_t sectors;
    } part[4];
    uint16_t signature;
} mbr_t;

typedef struct {
    uint8_t  jmp[3];
    uint8_t  oem[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  num_fats;
    uint16_t root_entry_count;
    uint16_t total_sectors_16;
    uint8_t  media;
    uint16_t fat_size_16;
    uint16_t sectors_per_track;
    uint16_t num_heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;

    uint32_t fat_size_32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info;
    uint16_t bk_boot_sector;
    uint8_t  reserved[12];
    uint8_t  drv_num;
    uint8_t  reserved1;
    uint8_t  boot_sig;
    uint32_t vol_id;
    uint8_t  vol_label[11];
    uint8_t  fs_type[8];
} fat32_bpb_t;

#pragma pack(pop)

static uint32_t cluster_to_lba(fat32_fs_t* fs, uint32_t cluster) {
    return fs->data_start_lba + (cluster - 2) * fs->sectors_per_cluster;
}

static int fat32_init(fat32_fs_t* fs, uint32_t partition_lba) {
    uint8_t buf[512];
    if (disk_read_sector(partition_lba, buf) != 0) return -1;

    fat32_bpb_t* bpb = (fat32_bpb_t*)buf;

    if (bpb->bytes_per_sector != 512) return -1;

    fs->lba_start           = partition_lba;
    fs->sectors_per_cluster = bpb->sectors_per_cluster;
    fs->reserved_sectors    = bpb->reserved_sectors;
    fs->num_fats            = bpb->num_fats;
    fs->sectors_per_fat     = bpb->fat_size_32;
    fs->root_cluster        = bpb->root_cluster;

    fs->fat_start_lba  = fs->lba_start + fs->reserved_sectors;
    fs->data_start_lba = fs->fat_start_lba + fs->num_fats * fs->sectors_per_fat;

    return 0;
}

int fat32_init_from_mbr(fat32_fs_t* fs) {
    uint8_t buf[512];
    if (disk_read_sector(0, buf) != 0) return -1;

    mbr_t* mbr = (mbr_t*)buf;
    if (mbr->signature != 0xAA55) return -1;

    // Find first FAT32 partition (type 0x0B or 0x0C)
    for (int i = 0; i < 4; i++) {
        uint8_t type = mbr->part[i].type;
        if (type == 0x0B || type == 0x0C) {
            uint32_t lba = mbr->part[i].lba_first;
            return fat32_init(fs, lba);
        }
    }

    return -1;
}

static uint32_t fat32_read_fat_entry(fat32_fs_t* fs, uint32_t cluster) {
    uint8_t buf[512];
    uint32_t fat_offset = cluster * 4;
    uint32_t sector = fs->fat_start_lba + (fat_offset / 512);
    uint32_t offset = fat_offset % 512;

    if (disk_read_sector(sector, buf) != 0) return 0x0FFFFFFF;

    uint32_t val = *(uint32_t*)(buf + offset);
    return val & 0x0FFFFFFF;
}

static int fat32_find_in_dir(fat32_fs_t* fs, uint32_t dir_cluster,
                             const char* name83, fat32_dirent_t* out) {
    uint8_t buf[512];

    uint32_t cluster = dir_cluster;
    while (cluster < 0x0FFFFFF8) {
        uint32_t lba = cluster_to_lba(fs, cluster);

        for (uint32_t s = 0; s < fs->sectors_per_cluster; s++) {
            if (disk_read_sector(lba + s, buf) != 0) return -1;

            fat32_dirent_t* ents = (fat32_dirent_t*)buf;
            for (int i = 0; i < 16; i++) { // 512 / 32
                if (ents[i].name[0] == 0x00) return -1; // end of dir
                if ((uint8_t)ents[i].name[0] == 0xE5) continue; // deleted
                if (ents[i].attr & 0x08) continue; // volume label

                if (!(ents[i].attr & 0x10)) { // not directory
                    int match = 1;
                    for (int j = 0; j < 11; j++) {
                        if (ents[i].name[j] != (uint8_t)name83[j]) {
                            match = 0;
                            break;
                        }
                    }
                    if (match) {
                        *out = ents[i];
                        return 0;
                    }
                }
            }
        }

        cluster = fat32_read_fat_entry(fs, cluster);
    }

    return -1;
}

int fat32_read_file(fat32_fs_t* fs, const char* name83, void* buf_out, uint32_t max) {
    fat32_dirent_t ent;
    if (fat32_find_in_dir(fs, fs->root_cluster, name83, &ent) != 0) return -1;

    uint32_t file_size = ent.file_size;
    if (file_size > max) file_size = max;

    uint32_t cluster = ((uint32_t)ent.fst_clus_hi << 16) | ent.fst_clus_lo;
    uint8_t* out = (uint8_t*)buf_out;
    uint32_t remaining = file_size;

    uint8_t sector_buf[512];

    while (cluster < 0x0FFFFFF8 && remaining > 0) {
        uint32_t lba = cluster_to_lba(fs, cluster);

        for (uint32_t s = 0; s < fs->sectors_per_cluster && remaining > 0; s++) {
            if (disk_read_sector(lba + s, sector_buf) != 0) return -1;

            uint32_t to_copy = remaining;
            if (to_copy > 512) to_copy = 512;

            for (uint32_t i = 0; i < to_copy; i++) {
                out[i] = sector_buf[i];
            }

            out += to_copy;
            remaining -= to_copy;
        }

        cluster = fat32_read_fat_entry(fs, cluster);
    }

    return file_size;
}

int fat32_list_root(fat32_fs_t* fs,
                    void (*cb)(const fat32_dirent_t* ent, void* user),
                    void* user) {
    uint8_t buf[512];
    uint32_t cluster = fs->root_cluster;

    while (cluster < 0x0FFFFFF8) {
        uint32_t lba = cluster_to_lba(fs, cluster);

        for (uint32_t s = 0; s < fs->sectors_per_cluster; s++) {
            if (disk_read_sector(lba + s, buf) != 0) return -1;

            fat32_dirent_t* ents = (fat32_dirent_t*)buf;
            for (int i = 0; i < 16; i++) {
                if (ents[i].name[0] == 0x00) return 0;      // end
                if ((uint8_t)ents[i].name[0] == 0xE5) continue;
                if (ents[i].attr & 0x08) continue;          // volume label
                if (ents[i].attr & 0x10) continue;          // skip dirs for now

                cb(&ents[i], user);
            }
        }

        cluster = fat32_read_fat_entry(fs, cluster);
    }

    return 0;
}