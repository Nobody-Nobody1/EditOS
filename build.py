import os
import shutil
import subprocess

SRC_DIR = "src"
BUILD_DIR = "build"

DISK_TEMPLATE = "fat32_template.img"
DISK_IMG = "disk.img"

def run(cmd):
    print(">>", cmd)
    subprocess.run(cmd, shell=True, check=True)

def write_lba(disk, lba, data):
    disk.seek(lba * 512)
    disk.write(data)

def build_all_c():
    print("=== Building all C files ===")
    objects = []
    for f in os.listdir(SRC_DIR):
        if f.endswith(".c"):
            src = os.path.join(SRC_DIR, f)
            obj = os.path.join(BUILD_DIR, f.replace(".c", ".o"))
            run(f"i686-elf-gcc -ffreestanding -m32 -Iinclude -c {src} -o {obj}")
            objects.append(obj)
    return objects

def build_kernel_entry():
    print("=== Building kernel_entry.asm ===")
    src = os.path.join(SRC_DIR, "kernel_entry.asm")
    out = os.path.join(BUILD_DIR, "kernel_entry.o")
    run(f"nasm -f elf32 {src} -o {out}")
    return out

def build_stage2_and_boot():
    print("=== Building boot.asm + stage2.asm ===")
    asm_bins = {}

    for f in ["boot.asm", "stage2.asm"]:
        src = os.path.join(SRC_DIR, f)
        out = os.path.join(BUILD_DIR, f.replace(".asm", ".bin"))
        run(f"nasm -f bin {src} -o {out}")
        asm_bins[f] = out

    return asm_bins

def build_kernel(c_objects, kernel_entry_obj):
    print("=== Linking kernel ===")
    obj_list = " ".join(c_objects + [kernel_entry_obj])

    kernel_elf = os.path.join(BUILD_DIR, "kernel.elf")
    kernel_bin = os.path.join(BUILD_DIR, "kernel.bin")

    run(f"i686-elf-ld -T linker.ld -nostdlib -o {kernel_elf} {obj_list}")
    run(f"i686-elf-objcopy -O binary {kernel_elf} {kernel_bin}")

    return kernel_bin

def build_disk(asm_bins):
    print("=== Building disk image ===")

    if not os.path.exists(DISK_TEMPLATE):
        raise FileNotFoundError("fat32_template.img missing!")

    shutil.copyfile(DISK_TEMPLATE, DISK_IMG)

    with open(DISK_IMG, "r+b") as d:

        # Boot sector
        print("Writing boot sector (LBA 0)")
        boot_bin = asm_bins["boot.asm"]
        with open(boot_bin, "rb") as b:
            data = b.read().ljust(512, b"\x00")
            write_lba(d, 0, data)

        # Stage2
        print("Writing stage2 (LBA 2)")
        stage2_bin = asm_bins["stage2.asm"]
        with open(stage2_bin, "rb") as s:
            data = s.read()
            if len(data) % 512 != 0:
                data += b"\x00" * (512 - (len(data) % 512))
            for i in range(0, len(data), 512):
                write_lba(d, 2 + i // 512, data[i:i+512])

        # NOTE: Kernel is NOT written here anymore.
        # It is already inside the FAT32 filesystem via fat32_inject.py.

def run_qemu():
    print("=== Running QEMU ===")
    run(f"qemu-system-i386 -drive file={DISK_IMG},format=raw")

def main():
    os.makedirs(BUILD_DIR, exist_ok=True)

    # 1. Build C files
    c_objects = build_all_c()

    # 2. Build kernel_entry.asm
    kernel_entry_obj = build_kernel_entry()

    # 3. Link kernel
    kernel_bin = build_kernel(c_objects, kernel_entry_obj)

    # 4. Inject kernel into FAT32 + generate kernel_info.inc
    run(f"python tools/fat32_inject.py {DISK_TEMPLATE} {kernel_bin} src/kernel_info.inc")

    # 5. Build boot.asm + stage2.asm (now kernel_info.inc exists!)
    asm_bins = build_stage2_and_boot()

    # 6. Build final disk image
    build_disk(asm_bins)

    # 7. Run QEMU
    run_qemu()

if __name__ == "__main__":
    main()