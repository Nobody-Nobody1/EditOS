#include <stdint.h>
#include "disk.h"

// I/O port helpers
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void insw(uint16_t port, void* addr, int count) {
    __asm__ volatile("rep insw"
                     : "+D"(addr), "+c"(count)
                     : "d"(port)
                     : "memory");
}

// ATA ports
#define ATA_PRIMARY_IO      0x1F0
#define ATA_PRIMARY_CTRL    0x3F6

#define ATA_REG_DATA        0x1F0
#define ATA_REG_ERROR       0x1F1
#define ATA_REG_SECCOUNT0   0x1F2
#define ATA_REG_LBA0        0x1F3
#define ATA_REG_LBA1        0x1F4
#define ATA_REG_LBA2        0x1F5
#define ATA_REG_HDDEVSEL    0x1F6
#define ATA_REG_COMMAND     0x1F7
#define ATA_REG_STATUS      0x1F7

#define ATA_CMD_READ_PIO    0x20
#define ATA_SR_BSY          0x80
#define ATA_SR_DRQ          0x08

static void ata_wait_bsy(void) {
    while (inb(ATA_REG_STATUS) & ATA_SR_BSY);
}

static void ata_wait_drq(void) {
    while (!(inb(ATA_REG_STATUS) & ATA_SR_DRQ));
}

int disk_read_sector(uint32_t lba, void* buf) {
    ata_wait_bsy();

    outb(ATA_REG_HDDEVSEL, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_REG_SECCOUNT0, 1);
    outb(ATA_REG_LBA0, (uint8_t)(lba));
    outb(ATA_REG_LBA1, (uint8_t)(lba >> 8));
    outb(ATA_REG_LBA2, (uint8_t)(lba >> 16));
    outb(ATA_REG_COMMAND, ATA_CMD_READ_PIO);

    ata_wait_bsy();
    ata_wait_drq();

    insw(ATA_REG_DATA, buf, 256); // 256 words = 512 bytes

    return 0;
}