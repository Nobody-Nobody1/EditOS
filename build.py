import os
import subprocess
import math

SRC = "src"
BUILD = "build"

DISK_IMG = "disk.img"
SECTOR_SIZE = 512

def run(cmd, capture_output=False):
    print(">>", cmd)
    if capture_output:
        result = subprocess.run(cmd, shell=True, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        return result.stdout
    else:
        subprocess.run(cmd, shell=True, check=True)
        return None

def sectors_needed(size):
    return math.ceil(size / SECTOR_SIZE)

def pad(data, sectors):
    return data.ljust(sectors * SECTOR_SIZE, b"\x00")

def get_kernel_entry(kernel_elf):
    out = run(f"i686-elf-objdump -f {kernel_elf}", capture_output=True)
    for line in out.splitlines():
        line = line.strip()
        if line.startswith("start address"):
            # line like: "start address 0x00010104"
            parts = line.split()
            addr_str = parts[-1]
            return int(addr_str, 16)
    raise RuntimeError("Could not find kernel entry point in objdump output")

def main():
    os.makedirs(BUILD, exist_ok=True)

    asm_files = [f for f in os.listdir(SRC) if f.endswith(".asm")]
    c_files   = [f for f in os.listdir(SRC) if f.endswith(".c")]

    stage1_bin = f"{BUILD}/stage1.bin"
    stage2_bin = f"{BUILD}/stage2.bin"

    # --- Assemble ASM files ---
    for f in asm_files:
        out = f"{BUILD}/{f.replace('.asm', '.bin')}"
        print(f"Assembling {f} -> {out}")
        run(f"nasm -f bin {SRC}/{f} -o {out}")

    if not os.path.exists(stage1_bin):
        raise Exception("stage1.asm must assemble to stage1.bin")
    if not os.path.exists(stage2_bin):
        raise Exception("stage2.asm must assemble to stage2.bin")

    # --- Compile C files ---
    obj_files = []
    for f in c_files:
        out = f"{BUILD}/{f.replace('.c', '.o')}"
        print(f"Compiling {f} -> {out}")
        run(f"i686-elf-gcc -ffreestanding -m32 -c {SRC}/{f} -o {out}")
        obj_files.append(out)

    # --- Link kernel ---
    kernel_elf = f"{BUILD}/kernel.elf"
    kernel_bin = f"{BUILD}/kernel.bin"

    objs = " ".join(obj_files)
    run(f"i686-elf-ld -T linker.ld -o {kernel_elf} {objs}")
    run(f"i686-elf-objcopy -O binary {kernel_elf} {kernel_bin}")

    # --- Calculate sector counts ---
    stage2_size = os.path.getsize(stage2_bin)
    kernel_size = os.path.getsize(kernel_bin)

    stage2_sectors = sectors_needed(stage2_size)
    kernel_sectors = sectors_needed(kernel_size)

    print(f"Stage2 size: {stage2_size} bytes → {stage2_sectors} sectors")
    print(f"Kernel size: {kernel_size} bytes → {kernel_sectors} sectors")

    # --- Get kernel entry point from ELF ---
    kernel_entry = get_kernel_entry(kernel_elf)
    print(f"Kernel entry: 0x{kernel_entry:08X}")

    # --- Build header block (512 bytes) ---
    header = bytearray(SECTOR_SIZE)
    header[0:2] = stage2_sectors.to_bytes(2, "little")
    header[2:4] = kernel_sectors.to_bytes(2, "little")
    header[4:8] = kernel_entry.to_bytes(4, "little")

    # --- Build disk image ---
    print(">> Building disk image...")
    with open(DISK_IMG, "wb") as d:
        # Stage1 (boot sector)
        with open(stage1_bin, "rb") as f:
            s1 = f.read()
        d.write(s1.ljust(SECTOR_SIZE, b"\x00"))

        # Header (sector 2)
        d.write(header)

        # Stage2 (after header)
        with open(stage2_bin, "rb") as f:
            s2 = f.read()
        d.write(pad(s2, stage2_sectors))

        # Kernel (after stage2)
        with open(kernel_bin, "rb") as f:
            k = f.read()
        d.write(pad(k, kernel_sectors))

    print(">> Disk image built successfully!")
    print(f"Layout: header=1 sector, stage2={stage2_sectors}, kernel={kernel_sectors}")

    # --- Run QEMU ---
    run(f"qemu-system-i386 -fda {DISK_IMG} -boot a")

if __name__ == "__main__":
    main()