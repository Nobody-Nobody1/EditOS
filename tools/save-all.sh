#!/bin/bash
set -e

echo "=== EditOS Artifact Saver (Hybrid) ==="

DEST="./artifacts"
mkdir -p "$DEST"
rm -rf "$DEST/32-bit"
rm -rf "$DEST/64-bit"
rm -rf "$DEST/syslinux"

mkdir -p "$DEST/32-bit"
mkdir -p "$DEST/64-bit"
mkdir -p "$DEST/syslinux"
mkdir -p "$DEST/uefi"

# --- Step 1: Kernel source directories inside project ---
KERNEL32="./kernel/32-bit/linux-6.6.7-32"
KERNEL64="./kernel/64-bit/linux-6.6.7-64"

if [ ! -d "$KERNEL32" ]; then
    echo "Error: 32-bit kernel source not found at $KERNEL32"
    exit 1
fi

if [ ! -d "$KERNEL64" ]; then
    echo "Error: 64-bit kernel source not found at $KERNEL64"
    exit 1
fi

echo "32-bit kernel: $KERNEL32"
echo "64-bit kernel: $KERNEL64"

# --- Step 2: Save 32-bit kernel artifacts ---
echo "Saving 32-bit kernel artifacts..."

cp "$KERNEL32/.config"              "$DEST/32-bit/kernel-config-32.txt"
cp "$KERNEL32/arch/x86/boot/bzImage" "$DEST/32-bit/bzImage32"
cp "$KERNEL32/vmlinux"              "$DEST/32-bit/vmlinux32"
cp "$KERNEL32/System.map"           "$DEST/32-bit/System.map32"

echo "Saved 32-bit artifacts."

# --- Step 3: Save 64-bit kernel artifacts ---
echo "Saving 64-bit kernel artifacts..."

cp "$KERNEL64/.config"              "$DEST/64-bit/kernel-config-64.txt"
cp "$KERNEL64/arch/x86/boot/bzImage" "$DEST/64-bit/bzImage64"
cp "$KERNEL64/vmlinux"              "$DEST/64-bit/vmlinux64"
cp "$KERNEL64/System.map"           "$DEST/64-bit/System.map64"

echo "Saved 64-bit artifacts."

# --- Step 4: Save Syslinux modules ---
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

echo "=== All artifacts saved successfully ==="