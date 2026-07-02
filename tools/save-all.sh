#!/bin/bash
set -e

echo "=== EditOS Artifact Saver (Unified 64-bit) ==="

DEST="./artifacts"
mkdir -p "$DEST"
rm -rf "$DEST/kernel"
rm -rf "$DEST/syslinux"
rm -rf "$DEST/uefi"

mkdir -p "$DEST/kernel"
mkdir -p "$DEST/syslinux"
mkdir -p "$DEST/uefi"

# --- Step 1: Kernel source directory ---
KERNEL="./kernel/64-bit/linux-6.6.7-64"

if [ ! -d "$KERNEL" ]; then
    echo "Error: 64-bit kernel source not found at $KERNEL"
    exit 1
fi

echo "64-bit kernel: $KERNEL"

# --- Step 2: Save kernel artifacts ---
echo "Saving 64-bit kernel artifacts..."

cp "$KERNEL/.config"               "$DEST/kernel/kernel-config.txt"
cp "$KERNEL/arch/x86/boot/bzImage" "$DEST/kernel/bzImage64"
cp "$KERNEL/vmlinux"               "$DEST/kernel/vmlinux64"
cp "$KERNEL/System.map"            "$DEST/kernel/System.map64"

echo "Saved 64-bit artifacts."

# --- Step 3: Save Syslinux modules ---
echo "Saving Syslinux modules..."

SYSLINUX_SRC="/usr/lib/syslinux/modules/bios"
SYSLINUX_DEST="$DEST/syslinux"

for mod in menu.c32 libcom32.c32 libutil.c32; do
    if [ -f "$SYSLINUX_SRC/$mod" ]; then
        cp "$SYSLINUX_SRC/$mod" "$SYSLINUX_DEST/"
        echo "Saved $mod"
    else
        echo "Warning: $mod not found in $SYSLINUX_SRC"
    fi
done

# --- Step 4: Save UEFI bootloader ---
echo "Saving UEFI bootloader..."

GRUB_EFI="/usr/lib/grub/x86_64-efi/monolithic/grubx64.efi"

if [ -f "$GRUB_EFI" ]; then
    cp "$GRUB_EFI" "$DEST/uefi/BOOTX64.EFI"
    echo "Saved BOOTX64.EFI (from monolithic grubx64.efi)"
else
    echo "ERROR: grubx64.efi not found in monolithic directory."
    exit 1
fi

echo "=== All artifacts saved successfully ==="