#!/bin/bash
set -e

echo "=== EditOS Artifact Saver (Syslinux-only, WSL-corrected) ==="

DEST="./artifacts"
mkdir -p "$DEST/kernel" "$DEST/syslinux" "$DEST/uefi"

# ------------------------------------------------------------
# 1. Kernel artifacts
# ------------------------------------------------------------
KERNEL="./kernel/64-bit/linux-6.6.7-64"

if [ ! -d "$KERNEL" ]; then
    echo "Error: 64-bit kernel source not found at $KERNEL"
    exit 1
fi

echo "[1] Saving kernel artifacts..."

cp "$KERNEL/.config"               "$DEST/kernel/kernel-config.txt"
cp "$KERNEL/arch/x86/boot/bzImage" "$DEST/kernel/bzImage64"
cp "$KERNEL/vmlinux"               "$DEST/kernel/vmlinux64"
cp "$KERNEL/System.map"            "$DEST/kernel/System.map64"

echo "✓ Kernel artifacts saved."

# ------------------------------------------------------------
# 2. Syslinux BIOS modules
# ------------------------------------------------------------
echo "[2] Saving Syslinux BIOS modules..."

SYSLINUX_BIOS="/usr/lib/syslinux/modules/bios"

for mod in menu.c32 libcom32.c32 libutil.c32; do
    if [ -f "$SYSLINUX_BIOS/$mod" ]; then
        cp "$SYSLINUX_BIOS/$mod" "$DEST/syslinux/"
        echo "✓ Saved BIOS module: $mod"
    else
        echo "⚠ Warning: BIOS module $mod not found in $SYSLINUX_BIOS"
    fi
done

# ------------------------------------------------------------
# 3. Syslinux UEFI loader (WSL-corrected)
# ------------------------------------------------------------
echo "[3] Saving Syslinux UEFI loader..."

# UEFI loader (syslinux.efi) lives here:
UEFI_LOADER="/usr/lib/SYSLINUX.EFI/efi64/syslinux.efi"

# UEFI core (ldlinux.e64) lives here:
UEFI_CORE="/usr/lib/syslinux/modules/efi64/ldlinux.e64"

if [ -f "$UEFI_LOADER" ] && [ -f "$UEFI_CORE" ]; then
    cp "$UEFI_LOADER" "$DEST/uefi/BOOTX64.EFI"
    cp "$UEFI_CORE"   "$DEST/uefi/"
    echo "✓ Saved Syslinux UEFI loader and core"
    echo "=== All artifacts saved successfully ==="
    exit 0
fi

echo "❌ ERROR: Could not find syslinux.efi or ldlinux.e64 on this system."
echo "Install syslinux-efi or provide the files manually."
exit 1