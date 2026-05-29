#pragma once
#include <stdint.h>

void disk_init(void);
void disk_read_sectors(uint32_t lba, uint8_t count, void* buffer);
void disk_write_sectors(uint32_t lba, uint8_t count, const void* buffer);

