import os
import struct
import math
import sys

DISK_PATH = "disk.img"
SECTOR_SIZE = 512
ENTRY_SIZE = 64
MAX_NAME_LEN = 32

def read_lba(f, lba, count=1):
    f.seek(lba * SECTOR_SIZE)
    return f.read(count * SECTOR_SIZE)

def write_lba(f, lba, data):
    f.seek(lba * SECTOR_SIZE)
    f.write(data)

def main():
    if len(sys.argv) != 2:
        print("Usage: python add_file.py <path-to-file>")
        return

    file_path = sys.argv[1]
    if not os.path.isfile(file_path):
        print("File not found:", file_path)
        return

    with open(DISK_PATH, "r+b") as disk:
        # --- Read FS header at LBA 41 ---
        header = read_lba(disk, 41)
        magic = header[0:8]
        if magic != b"EDITFS\0\0":
            print("Not an EDITFS disk.")
            return

        version, max_entries, table_lba, data_start_lba = struct.unpack_from("<IIII", header, 8)

        # --- Read entire file table ---
        table_sectors = 6
        table_bytes = table_sectors * SECTOR_SIZE
        table = read_lba(disk, table_lba, table_sectors)

        # --- Find free entry and highest used LBA ---
        free_index = None
        highest_lba = data_start_lba

        for i in range(max_entries):
            offset = i * ENTRY_SIZE
            entry = table[offset:offset + ENTRY_SIZE]
            flags = entry[32 + 4 + 4]  # name[32], start_lba[4], size[4], then flags

            if flags == 0 and free_index is None:
                free_index = i

            if flags != 0:
                start_lba, size_bytes = struct.unpack_from("<II", entry, 32)
                sectors = math.ceil(size_bytes / SECTOR_SIZE)
                end_lba = start_lba + sectors
                if end_lba > highest_lba:
                    highest_lba = end_lba

        if free_index is None:
            print("No free file entries left.")
            return

        # --- Read file to add ---
        with open(file_path, "rb") as f:
            data = f.read()

        size_bytes = len(data)
        sectors_needed = math.ceil(size_bytes / SECTOR_SIZE)
        start_lba = highest_lba

        # --- Write file data ---
        padded = data + b"\x00" * (sectors_needed * SECTOR_SIZE - size_bytes)
        write_lba(disk, start_lba, padded)

        # --- Build new entry ---
        name = os.path.basename(file_path).encode("ascii", errors="ignore")[:MAX_NAME_LEN]
        name = name.ljust(MAX_NAME_LEN, b"\x00")

        entry = bytearray(ENTRY_SIZE)
        entry[0:32] = name
        struct.pack_into("<I", entry, 32, start_lba)
        struct.pack_into("<I", entry, 36, size_bytes)
        entry[40] = 1  # flags = used

        # --- Store entry back into table ---
        offset = free_index * ENTRY_SIZE
        table = bytearray(table)
        table[offset:offset + ENTRY_SIZE] = entry
        write_lba(disk, table_lba, table)

        print(f"Added {file_path} as entry {free_index}, LBA {start_lba}, {size_bytes} bytes.")

if __name__ == "__main__":
    main()