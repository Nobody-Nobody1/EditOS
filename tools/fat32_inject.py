import struct
import sys
import os

def read(bs, off, size):
    return bs[off:off+size]

def le16(b):
    return struct.unpack("<H", b)[0]

def le32(b):
    return struct.unpack("<I", b)[0]

def to_83(name):
    name = name.upper()
    if "." in name:
        n, e = name.split(".", 1)
    else:
        n, e = name, ""
    n = (n[:8]).ljust(8, " ")
    e = (e[:3]).ljust(3, " ")
    return (n + e).encode("ascii")

def inject_file(img_path, host_file, out_inc=None):
    with open(img_path, "r+b") as f:
        bs = f.read(512)

        bytes_per_sector     = le16(read(bs, 11, 2))
        sectors_per_cluster  = bs[13]
        reserved             = le16(read(bs, 14, 2))
        num_fats             = bs[16]
        fat_size             = le32(read(bs, 36, 4))
        root_cluster         = le32(read(bs, 44, 4))

        fat_start  = reserved * bytes_per_sector
        data_start = (reserved + num_fats * fat_size) * bytes_per_sector

        def cluster_to_offset(c):
            return data_start + (c - 2) * sectors_per_cluster * bytes_per_sector

        # Load FAT
        f.seek(fat_start)
        fat = bytearray(f.read(fat_size * bytes_per_sector))

        def get_fat(c):
            return le32(fat[c*4:c*4+4])

        def set_fat(c, v):
            fat[c*4:c*4+4] = struct.pack("<I", v)

        # Find free clusters
        free = [i for i in range(2, len(fat)//4) if get_fat(i) == 0]

        data = open(host_file, "rb").read()
        cluster_bytes = sectors_per_cluster * bytes_per_sector
        needed = (len(data) + cluster_bytes - 1) // cluster_bytes

        chain = free[:needed]
        if len(chain) < needed:
            raise RuntimeError("Not enough free clusters")

        for i in range(len(chain) - 1):
            set_fat(chain[i], chain[i+1])
        set_fat(chain[-1], 0x0FFFFFFF)

        # Write FAT back (all copies)
        for fat_idx in range(num_fats):
            f.seek(fat_start + fat_idx * fat_size * bytes_per_sector)
            f.write(fat)

        # Write file data
        pos = 0
        for c in chain:
            f.seek(cluster_to_offset(c))
            chunk = data[pos:pos + cluster_bytes]
            f.write(chunk.ljust(cluster_bytes, b"\x00"))
            pos += len(chunk)

        # Write directory entry in root dir
        f.seek(cluster_to_offset(root_cluster))
        entry = to_83(os.path.basename(host_file))
        entry += b"\x20"          # attr: archive
        entry += b"\x00" * 8      # reserved / time fields (simplified)
        entry += struct.pack("<H", 0)  # time
        entry += struct.pack("<H", 0)  # date
        entry += struct.pack("<H", chain[0] & 0xFFFF)
        entry += struct.pack("<H", chain[0] >> 16)
        entry += struct.pack("<I", len(data))

        # Find empty slot
        while True:
            b = f.read(32)
            if not b or b[0] in (0x00, 0xE5):
                f.seek(-32, 1)
                f.write(entry)
                break

    start_cluster = chain[0]
    print(f"Injected {host_file} into {img_path}")
    print(f"Start cluster: {start_cluster}")

    if out_inc:
        with open(out_inc, "w") as inc:
            inc.write(f"%define KERNEL_START_CLUSTER {start_cluster}\n")
        print(f"Wrote {out_inc} with KERNEL_START_CLUSTER = {start_cluster}")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: fat32_inject.py <image> <file> [out_inc]")
        sys.exit(1)

    img = sys.argv[1]
    host = sys.argv[2]
    out_inc = sys.argv[3] if len(sys.argv) >= 4 else None

    inject_file(img, host, out_inc)