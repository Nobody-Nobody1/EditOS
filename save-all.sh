#!/bin/bash
set -e

echo "=== EditOS Artifact Saver ==="

DEST="./artifacts"
rm -rf "$DEST"
mkdir -p "$DEST"

# --- Step 1: Find kernel source directory in $HOME/linux-* ---
KERNEL_SRC=$(find "$HOME" -maxdepth 1 -type d -name "linux-*" | head -n 1)

if [ -z "$KERNEL_SRC" ]; then
    echo "Error: No kernel source directory found in \$HOME/linux-*"
    exit 1
fi

echo "Detected kernel source: $KERNEL_SRC"

# --- Step 2: Define kernel artifact paths ---
CONFIG_FILE="$KERNEL_SRC/.config"
BZIMAGE="$KERNEL_SRC/arch/x86/boot/bzImage"
VMLINUX="$KERNEL_SRC/vmlinux"
SYSTEM_MAP="$KERNEL_SRC/System.map"

# --- Step 3: Save kernel config ---
if [ -f "$CONFIG_FILE" ]; then
    cp "$CONFIG_FILE" "$DEST/kernel-config.txt"
    echo "Saved kernel-config.txt"
else
    echo "Warning: .config not found."
fi

# --- Step 4: Save bzImage ---
if [ -f "$BZIMAGE" ]; then
    cp "$BZIMAGE" "$DEST/bzImage"
    echo "Saved bzImage"
else
    echo "Error: bzImage not found in kernel source."
    exit 1
fi

# --- Step 5: Save kernel.img (copy of bzImage) ---
cp "$BZIMAGE" "$DEST/kernel.img"
echo "Saved kernel.img"

# --- Step 6: Save vmlinux ---
if [ -f "$VMLINUX" ]; then
    cp "$VMLINUX" "$DEST/vmlinux"
    echo "Saved vmlinux"
else
    echo "Warning: vmlinux not found — GDB symbolic debugging will not work."
fi

# --- Step 7: Save System.map ---
if [ -f "$SYSTEM_MAP" ]; then
    cp "$SYSTEM_MAP" "$DEST/System.map"
    echo "Saved System.map"
else
    echo "Warning: System.map not found."
fi

echo "=== All artifacts saved to $DEST ==="