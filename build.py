import os
import subprocess
import struct

# Paths
SRC = "src"
BUILD = "build"

STAGE1 = f"{BUILD}/stage1.bin"
STAGE2 = f"{BUILD}/stage2.bin"
KERNEL_O = f"{BUILD}/kernel.o"
KERNEL_ELF = f"{BUILD}/kernel.elf"
KERNEL_BIN = f"{BUILD}/kernel.bin"
DISK_IMG = "disk.img"

# Sector layout
STAGE2_SECTORS = 4
KERNEL_SECTORS = 8
SECTOR_SIZE = 512

def run(cmd):
    print(">>", cmd)
    subprocess.run(cmd, shell=True, check=True)

def pad(data, sectors):
    return data.ljust(sectors * SECTOR_SIZE, b"\x00")

def main():
    os.makedirs(BUILD, exist_ok=True)

    # --- Assemble stage1 ---
    run(f"nasm -f bin {SRC}/stage1.asm -o {STAGE1}")

    # --- Assemble stage2 ---
    run(f"nasm -f bin {SRC}/stage2.asm -o {STAGE2}")

    # --- Compile kernel ---
    run(f"i686-elf-gcc -ffreestanding -m32 -c {SRC}/kernel.c -o {KERNEL_O}")

    # --- Link kernel ---
    run(f"i686-elf-ld -T linker.ld -o {KERNEL_ELF} {KERNEL_O}")

    # --- Convert kernel ELF → flat binary ---
    run(f"i686-elf-objcopy -O binary {KERNEL_ELF} {KERNEL_BIN}")

    # --- Build disk image ---
    print(">> Building disk image...")
    with open(DISK_IMG, "wb") as d:

        # Stage1 (boot sector)
        with open(STAGE1, "rb") as f:
            s1 = f.read()
        d.write(s1.ljust(SECTOR_SIZE, b"\x00"))

        # Stage2 (4 sectors)
        with open(STAGE2, "rb") as f:
            s2 = f.read()
        d.write(pad(s2, STAGE2_SECTORS))

        # Kernel (8 sectors)
        with open(KERNEL_BIN, "rb") as f:
            k = f.read()
        d.write(pad(k, KERNEL_SECTORS))

    print(">> Disk image built successfully!")

    # --- Run QEMU ---
    run(f"qemu-system-i386 -fda {DISK_IMG} -boot a")

if __name__ == "__main__":
    main()