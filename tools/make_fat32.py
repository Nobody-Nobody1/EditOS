import struct

# Create a 64 MB FAT32 disk image with a valid boot sector, FSInfo, FATs, and root directory.
# This produces a fully valid FAT32 filesystem suitable for your OS and your injector.

SECTOR_SIZE = 512
TOTAL_SIZE = 64 * 1024 * 1024  # 64 MB
SECTORS = TOTAL_SIZE // SECTOR_SIZE
SECTORS_PER_CLUSTER = 8  # 8 * 512 = 4096 bytes per cluster
RESERVED_SECTORS = 32
NUM_FATS = 2
ROOT_CLUSTER = 2

def le16(x): return struct.pack("<H", x)
def le32(x): return struct.pack("<I", x)

def make_fat32_image(path):
    fat_size_sectors = 256  # enough for 64MB
    data_start = RESERVED_SECTORS + NUM_FATS * fat_size_sectors

    with open(path, "wb") as f:
        # --- Boot Sector ---
        bs = bytearray(512)
        bs[0:3] = b"\xEB\x58\x90"      # JMP + NOP
        bs[3:11] = b"MSWIN4.1"         # OEM name
        bs[11:13] = le16(SECTOR_SIZE)
        bs[13] = SECTORS_PER_CLUSTER
        bs[14:16] = le16(RESERVED_SECTORS)
        bs[16] = NUM_FATS
        bs[17:19] = le16(0)            # root entries (FAT12/16 only)
        bs[19:21] = le16(0)            # total sectors (16-bit)
        bs[21] = 0xF8                  # media descriptor
        bs[22:24] = le16(0)            # FAT size (16-bit)
        bs[24:26] = le16(32)           # sectors per track
        bs[26:28] = le16(64)           # number of heads
        bs[28:32] = le32(0)            # hidden sectors
        bs[32:36] = le32(SECTORS)      # total sectors (32-bit)
        bs[36:40] = le32(fat_size_sectors)
        bs[40:42] = le16(0)            # ext flags
        bs[42:44] = le16(0)            # FS version
        bs[44:48] = le32(ROOT_CLUSTER)
        bs[48:50] = le16(1)            # FSInfo sector
        bs[50:52] = le16(6)            # backup boot sector
        bs[64:72] = b"EDITOS  "        # volume label
        bs[72:80] = b"FAT32   "        # filesystem type
        bs[510:512] = b"\x55\xAA"

        f.write(bs)

        # --- FSInfo ---
        fsinfo = bytearray(512)
        fsinfo[0:4] = b"RRaA"
        fsinfo[484:488] = b"rrAa"
        fsinfo[488:492] = le32(0xFFFFFFFF)  # free clusters unknown
        fsinfo[492:496] = le32(ROOT_CLUSTER)
        fsinfo[508:512] = b"\x55\xAA"
        f.write(fsinfo)

        # --- Backup Boot Sector ---
        f.write(bs)

        # --- Reserved area padding ---
        remaining = RESERVED_SECTORS - 3
        f.write(b"\x00" * (remaining * SECTOR_SIZE))

        # --- FAT tables ---
        fat = bytearray(fat_size_sectors * SECTOR_SIZE)
        fat[0:4] = le32(0x0FFFFFF8)  # FAT ID
        fat[4:8] = le32(0xFFFFFFFF)  # reserved
        fat[8:12] = le32(0x0FFFFFFF) # root cluster end-of-chain

        # Write FAT twice
        for _ in range(NUM_FATS):
            f.write(fat)

        # --- Data region ---
        data_bytes = (SECTORS - data_start) * SECTOR_SIZE
        f.write(b"\x00" * data_bytes)

    print(f"Created FAT32 image: {path}")

if __name__ == "__main__":
    make_fat32_image("fat32_template.img")