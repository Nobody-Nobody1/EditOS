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
# 2. Syslinux BIOS modules (portable search)
# ------------------------------------------------------------
echo "[2] Searching for Syslinux BIOS modules inside syslinux-6.03..."

SYSLINUX_SRC="./syslinux-6.03"

# Required BIOS modules
BIOS_MODULES=("menu.c32" "libcom32.c32" "libutil.c32")

for mod in "${BIOS_MODULES[@]}"; do
    MOD_PATH=$(find "$SYSLINUX_SRC" -type f -name "$mod" 2>/dev/null | head -n 1)
    if [ -n "$MOD_PATH" ]; then
        cp "$MOD_PATH" "$DEST/syslinux/"
        echo "✓ Found and saved BIOS module: $mod"
    else
        echo "❌ ERROR: Could not find BIOS module: $mod in $SYSLINUX_SRC"
        exit 1
    fi
done

# ------------------------------------------------------------
# 3. Syslinux UEFI loader + core (portable search)
# ------------------------------------------------------------
echo "[3] Searching for Syslinux UEFI loader and core inside syslinux-6.03..."

UEFI_LOADER=$(find "$SYSLINUX_SRC" -type f -name "syslinux.efi" 2>/dev/null | head -n 1)
UEFI_CORE=$(find "$SYSLINUX_SRC" -type f -name "ldlinux.e64" 2>/dev/null | head -n 1)

if [ -n "$UEFI_LOADER" ] && [ -n "$UEFI_CORE" ]; then
    cp "$UEFI_LOADER" "$DEST/uefi/BOOTX64.EFI"
    cp "$UEFI_CORE"   "$DEST/uefi/"
    echo "✓ Found and saved Syslinux UEFI loader and core"
    echo "=== All artifacts saved successfully ==="
    exit 0
else
    echo "❌ ERROR: Missing UEFI loader or core:"
    echo "    syslinux.efi found: $UEFI_LOADER"
    echo "    ldlinux.e64 found:  $UEFI_CORE"
    exit 1
fi