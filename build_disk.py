import struct

DISK_SIZE = 10 * 1024 * 1024
SECTOR_SIZE = 512

BOOT_BIN = "build/boot.bin"
BOOT_LST = "build/boot.lst"
KERNEL_BIN = "build/kernel.bin"
DISK_IMG = "disk.img"


def write_lba(disk, lba, data):
    disk.seek(lba * SECTOR_SIZE)
    disk.write(data)


def pad_to_sector(data):
    if len(data) % SECTOR_SIZE == 0:
        return data
    return data + b"\x00" * (SECTOR_SIZE - (len(data) % SECTOR_SIZE))


# ---------------------------------------------------------
# Locate kernel_sectors offset inside boot.lst
# ---------------------------------------------------------
print("Reading bootloader symbol table...")

kernel_sectors_offset = None

with open(BOOT_LST, "r") as f:
    for line in f:
        if "kernel_sectors" in line and "db" in line:
            # Example line:
            # 155 00000118 00  kernel_sectors db 0
            parts = line.split()
            # parts[1] = "00000118"
            kernel_sectors_offset = int(parts[1], 16)
            break

if kernel_sectors_offset is None:
    raise ValueError("Could not find kernel_sectors in boot.lst")

print(f"kernel_sectors found at offset {hex(kernel_sectors_offset)}")


# ---------------------------------------------------------
# Load bootloader
# ---------------------------------------------------------
with open(BOOT_BIN, "rb") as f:
    boot = bytearray(f.read())

if len(boot) != 512:
    raise ValueError("Bootloader must be exactly 512 bytes")


# ---------------------------------------------------------
# Load kernel and compute padded size
# ---------------------------------------------------------
with open(KERNEL_BIN, "rb") as f:
    kernel = f.read()

kernel_padded = pad_to_sector(kernel)
kernel_sectors = len(kernel_padded) // SECTOR_SIZE

print(f"Kernel padded sectors = {kernel_sectors}")


# ---------------------------------------------------------
# Patch bootloader
# ---------------------------------------------------------
boot[kernel_sectors_offset] = kernel_sectors

with open(BOOT_BIN, "wb") as f:
    f.write(boot)


# ---------------------------------------------------------
# Create disk image
# ---------------------------------------------------------
with open(DISK_IMG, "wb") as disk:
    disk.truncate(DISK_SIZE)

with open(DISK_IMG, "r+b") as disk:
    write_lba(disk, 0, boot)
    write_lba(disk, 1, kernel_padded)


# ---------------------------------------------------------
# Filesystem layout
# ---------------------------------------------------------
FS_HEADER_LBA = 1 + kernel_sectors
FILE_TABLE_LBA = FS_HEADER_LBA + 1
FILE_TABLE_SECTORS = 6
DATA_START_LBA = FILE_TABLE_LBA + FILE_TABLE_SECTORS

print("\nFilesystem layout:")
print("  FS_HEADER_LBA      =", FS_HEADER_LBA)
print("  FILE_TABLE_LBA     =", FILE_TABLE_LBA)
print("  DATA_START_LBA     =", DATA_START_LBA)


# ---------------------------------------------------------
# Write filesystem header
# ---------------------------------------------------------
with open(DISK_IMG, "r+b") as disk:
    header = b"EDITFS\0\0"
    header += struct.pack("<I", 1)
    header += struct.pack("<I", 48)
    header += struct.pack("<I", FILE_TABLE_LBA)
    header += struct.pack("<I", DATA_START_LBA)
    header = header.ljust(SECTOR_SIZE, b"\x00")
    write_lba(disk, FS_HEADER_LBA, header)


# ---------------------------------------------------------
# Clear file table
# ---------------------------------------------------------
with open(DISK_IMG, "r+b") as disk:
    empty = b"\x00" * (FILE_TABLE_SECTORS * SECTOR_SIZE)
    write_lba(disk, FILE_TABLE_LBA, empty)

print("\n Done! disk.img is ready.")