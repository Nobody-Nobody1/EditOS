import struct

DISK_SIZE = 10 * 1024 * 1024      # 10 MB disk
SECTOR_SIZE = 512

def write_lba(disk, lba, data):
    disk.seek(lba * SECTOR_SIZE)
    disk.write(data)

def pad_to_sector(data):
    if len(data) % SECTOR_SIZE == 0:
        return data
    return data + b"\x00" * (SECTOR_SIZE - (len(data) % SECTOR_SIZE))

print("Creating disk image...")
with open("disk.img", "wb") as disk:
    disk.truncate(DISK_SIZE)

# -------------------------
# Write bootloader
# -------------------------
print("Writing bootloader...")
with open("disk.img", "r+b") as disk:
    with open("build/boot.bin", "rb") as boot:
        boot_data = boot.read()
        if len(boot_data) != 512:
            raise ValueError("Bootloader must be exactly 512 bytes")
        write_lba(disk, 0, boot_data)

# -------------------------
# Write kernel
# -------------------------
print("Writing kernel...")
with open("disk.img", "r+b") as disk:
    with open("build/kernel.bin", "rb") as kernel:
        kernel_data = kernel.read()
        kernel_padded = pad_to_sector(kernel_data)
        kernel_sectors = len(kernel_padded) // SECTOR_SIZE

        write_lba(disk, 1, kernel_padded)

# -------------------------
# Compute filesystem layout
# -------------------------
FS_HEADER_LBA = 1 + kernel_sectors
FILE_TABLE_LBA = FS_HEADER_LBA + 1
FILE_TABLE_SECTORS = 6
DATA_START_LBA = FILE_TABLE_LBA + FILE_TABLE_SECTORS

print("Filesystem layout:")
print("  Kernel sectors     =", kernel_sectors)
print("  FS_HEADER_LBA      =", FS_HEADER_LBA)
print("  FILE_TABLE_LBA     =", FILE_TABLE_LBA)
print("  FILE_TABLE_SECTORS =", FILE_TABLE_SECTORS)
print("  DATA_START_LBA     =", DATA_START_LBA)

# -------------------------
# Write filesystem header
# -------------------------
print("Writing filesystem header...")
with open("disk.img", "r+b") as disk:
    header = b"EDITFS\0\0"                     # magic (8 bytes)
    header += struct.pack("<I", 1)             # version
    header += struct.pack("<I", 48)            # max entries
    header += struct.pack("<I", FILE_TABLE_LBA)
    header += struct.pack("<I", DATA_START_LBA)
    header = header.ljust(SECTOR_SIZE, b"\x00")
    write_lba(disk, FS_HEADER_LBA, header)

# -------------------------
# Clear file table
# -------------------------
print("Clearing file table...")
with open("disk.img", "r+b") as disk:
    empty = b"\x00" * (FILE_TABLE_SECTORS * SECTOR_SIZE)
    write_lba(disk, FILE_TABLE_LBA, empty)

print("Done! disk.img is ready.")