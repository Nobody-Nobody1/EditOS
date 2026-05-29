#include <stdint.h>
#include "disk.h"

struct DiskAddressPacket {
    uint8_t  size;
    uint8_t  reserved;
    uint16_t sectors;
    uint16_t offset;
    uint16_t segment;
    uint32_t lba_low;
    uint32_t lba_high;
} __attribute__((packed));

#define ATA_PRIMARY_IO      0x1F0
#define ATA_PRIMARY_CTRL    0x3F6

#define ATA_REG_DATA        0x00
#define ATA_REG_ERROR       0x01
#define ATA_REG_SECCOUNT0   0x02
#define ATA_REG_LBA0        0x03
#define ATA_REG_LBA1        0x04
#define ATA_REG_LBA2        0x05
#define ATA_REG_HDDEVSEL    0x06
#define ATA_REG_COMMAND     0x07
#define ATA_REG_STATUS      0x07

#define ATA_CMD_READ_PIO    0x20
#define ATA_SR_BSY          0x80
#define ATA_SR_DRQ          0x08

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static void ata_wait_bsy(void) {
    while (inb(ATA_PRIMARY_IO + ATA_REG_STATUS) & ATA_SR_BSY);
}

static void ata_wait_drq(void) {
    while (!(inb(ATA_PRIMARY_IO + ATA_REG_STATUS) & ATA_SR_DRQ));
}

void disk_init(void) {
    // Nothing needed for ATA PIO init in QEMU
}

void disk_read_sectors(uint32_t lba, uint8_t count, void* buffer) {
    uint16_t* buf = (uint16_t*)buffer;

    ata_wait_bsy();

    outb(ATA_PRIMARY_IO + ATA_REG_HDDEVSEL, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_PRIMARY_IO + ATA_REG_SECCOUNT0, count);
    outb(ATA_PRIMARY_IO + ATA_REG_LBA0, (uint8_t)(lba));
    outb(ATA_PRIMARY_IO + ATA_REG_LBA1, (uint8_t)(lba >> 8));
    outb(ATA_PRIMARY_IO + ATA_REG_LBA2, (uint8_t)(lba >> 16));
    outb(ATA_PRIMARY_IO + ATA_REG_COMMAND, ATA_CMD_READ_PIO);

    for (uint8_t s = 0; s < count; s++) {
        ata_wait_bsy();
        ata_wait_drq();

        for (int i = 0; i < 256; i++) {
            buf[i] = inw(ATA_PRIMARY_IO + ATA_REG_DATA);
        }

        buf += 256;
    }
}

void disk_write_sectors(uint32_t lba, uint8_t count, const void* buffer) {
    const uint16_t* buf = (const uint16_t*)buffer;

    ata_wait_bsy();

    // Select drive + LBA mode
    outb(ATA_PRIMARY_IO + ATA_REG_HDDEVSEL, 0xE0 | ((lba >> 24) & 0x0F));

    // Sector count
    outb(ATA_PRIMARY_IO + ATA_REG_SECCOUNT0, (uint8_t)count);

    // LBA low/mid/high
    outb(ATA_PRIMARY_IO + ATA_REG_LBA0, (uint8_t)(lba));
    outb(ATA_PRIMARY_IO + ATA_REG_LBA1, (uint8_t)(lba >> 8));
    outb(ATA_PRIMARY_IO + ATA_REG_LBA2, (uint8_t)(lba >> 16));

    // Write command
    outb(ATA_PRIMARY_IO + ATA_REG_COMMAND, 0x30); // WRITE SECTORS

    for (uint32_t s = 0; s < count; s++) {
        ata_wait_bsy();
        ata_wait_drq();

        // Write 256 words (512 bytes)
        for (int i = 0; i < 256; i++) {
            outw(ATA_PRIMARY_IO + ATA_REG_DATA, buf[i]);
        }

        buf += 256;
    }
}