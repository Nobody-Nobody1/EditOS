import struct

SECTOR_SIZE = 512
ENTRY_SIZE = 64
MAX_ENTRIES = 48
FILE_TABLE_SECTORS = 6

def read_lba(f, lba, count=1):
    f.seek(lba * SECTOR_SIZE)
    return f.read(count * SECTOR_SIZE)

def parse_header(data):
    magic = data[0:8]
    version, max_entries, table_lba, data_start_lba = struct.unpack("<IIII", data[8:24])
    return {
        "magic": magic,
        "version": version,
        "max_entries": max_entries,
        "table_lba": table_lba,
        "data_start_lba": data_start_lba
    }

def parse_entry(data):
    name = data[0:32].rstrip(b"\x00").decode("ascii", errors="ignore")
    start_lba, size_bytes = struct.unpack("<II", data[32:40])
    flags = data[40]
    return {
        "name": name,
        "start_lba": start_lba,
        "size_bytes": size_bytes,
        "flags": flags
    }

def list_files(disk_path):
    with open(disk_path, "rb") as f:
        header = parse_header(read_lba(f, FS_HEADER_LBA))
        print("=== EditFS Header ===")
        for k, v in header.items():
            print(f"{k}: {v}")

        print("\n=== File Table ===")
        table = read_lba(f, header["table_lba"], FILE_TABLE_SECTORS)

        for i in range(header["max_entries"]):
            entry_data = table[i*ENTRY_SIZE:(i+1)*ENTRY_SIZE]
            entry = parse_entry(entry_data)

            if entry["flags"] != 0:
                print(f"[{i}] {entry['name']}  ({entry['size_bytes']} bytes)  LBA={entry['start_lba']}")

def read_file(disk_path, filename):
    with open(disk_path, "rb") as f:
        header = parse_header(read_lba(f, FS_HEADER_LBA))
        table = read_lba(f, header["table_lba"], FILE_TABLE_SECTORS)

        for i in range(header["max_entries"]):
            entry_data = table[i*ENTRY_SIZE:(i+1)*ENTRY_SIZE]
            entry = parse_entry(entry_data)

            if entry["flags"] != 0 and entry["name"] == filename:
                sectors = (entry["size_bytes"] + 511) // 512
                data = read_lba(f, entry["start_lba"], sectors)
                return data[:entry["size_bytes"]].decode("ascii", errors="ignore")

        return None

if __name__ == "__main__":
    FS_HEADER_LBA = int(input("Enter FS_HEADER_LBA (printed by build_disk.py): "))
    disk = "disk.img"

    print("\n1 = List files")
    print("2 = Read file")
    choice = input("> ")

    if choice == "1":
        list_files(disk)
    elif choice == "2":
        name = input("Filename: ")
        content = read_file(disk, name)
        if content is None:
            print("File not found.")
        else:
            print("\n=== File Content ===")
            print(content)