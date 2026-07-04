#!/bin/bash
set -euo pipefail

IMAGE="EditOS.img"
OVMF_CODE="artifacts/edk2/OVMF_CODE.fd"
OVMF_VARS="artifacts/edk2/OVMF_VARS.fd"

# Ensure OVMF directory exists
mkdir -p artifacts/edk2

# Validate OVMF_CODE.fd is non-empty and looks real
if [ ! -s "$OVMF_CODE" ]; then
    echo "ERROR: OVMF_CODE.fd exists but is empty or invalid."
    echo "Run: make save"
    exit 1
fi

echo "=== Using OVMF_CODE.fd ==="
strings "$OVMF_CODE" | grep -Ei "OVMF|EDK2|FatDxe|Virtio|Ahci|Nvme" || {
    echo "WARNING: OVMF_CODE.fd appears incomplete."
}

# Validate OVMF_VARS.fd is exactly 4MB
if [ "$(stat -c%s "$OVMF_VARS")" -ne $((4*1024*1024)) ]; then
    echo "ERROR: OVMF_VARS.fd is not 4MB. Regenerate with: make save"
    exit 1
fi

UNAME_S=$(uname -s)
if [ "$UNAME_S" = "Linux" ]; then
    QEMU="qemu-system-x86_64"
else
    QEMU="qemu-system-x86_64.exe"
fi

# Always clean loop devices before booting
bash ./tools/nuke-loops.sh

run_bios() {
    echo "==> Running EditOS in BIOS mode"
    $QEMU \
        -m 512M \
        -drive file="$IMAGE",format=raw \
        -vga std \
        -display sdl \
        -boot order=c
}

run_uefi_virtio() {
    echo "==> Trying UEFI boot using VirtIO Block..."
    $QEMU \
        -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
        -drive if=pflash,format=raw,file="$OVMF_VARS" \
        -m 512M \
        -drive file="$IMAGE",format=raw,if=none,id=disk \
        -device virtio-blk-pci,drive=disk \
        -vga std \
        -display sdl \
        -boot order=d
}

run_uefi_ahci() {
    echo "==> Falling back to UEFI boot using AHCI SATA..."
    $QEMU \
        -m 512M \
        -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
        -drive if=pflash,format=raw,file="$OVMF_VARS" \
        -drive file="$IMAGE",format=raw,if=none,id=hd \
        -device ahci,id=ahci \
        -device ide-hd,drive=hd,bus=ahci.0 \
        -vga std \
        -display sdl \
        -boot order=d
}

run_uefi() {
    # Try VirtIO first
    run_uefi_virtio || {
        echo "==> VirtIO boot failed — switching to AHCI SATA."
        run_uefi_ahci
    }
}

case "${1:-}" in
    bios)
        run_bios
        ;;
    uefi)
        run_uefi
        ;;
    *)
        echo "Usage:"
        echo "  ./run.sh bios   # Boot using BIOS"
        echo "  ./run.sh uefi   # Boot using OVMF UEFI"
        exit 1
        ;;
esac