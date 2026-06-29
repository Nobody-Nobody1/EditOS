#!/bin/bash

# Where to save everything (safe for GitHub)
DEST="./artifacts"

# Clear old artifacts
rm -rf "$DEST"
mkdir -p "$DEST"

# --- Autodetect kernel source directory ---
KERNEL_SRC=$(find "$HOME" -type f -name "bzImage" -path "*/arch/x86/boot/*" \
    -exec dirname {} \; | sed 's|/arch/x86/boot||' | head -n 1)

if [ -z "$KERNEL_SRC" ]; then
    echo "Error: Could not autodetect kernel source directory."
    exit 1
fi

echo "Detected kernel source: $KERNEL_SRC"

# Kernel artifacts
CONFIG_FILE="$KERNEL_SRC/.config"
BZIMAGE="$KERNEL_SRC/arch/x86/boot/bzImage"

# Timestamp
TS=$(date +%Y%m%d-%H%M%S)

# --- Save kernel config ---
cp "$CONFIG_FILE" "$DEST/kernel-config-$TS.txt"
echo "Saved config."

# --- Save bzImage ---
cp "$BZIMAGE" "$DEST/bzImage-$TS"
echo "Saved bzImage."

# --- Save kernel.img (copy of bzImage) ---
cp "$BZIMAGE" "$DEST/kernel-$TS.img"
echo "Saved kernel.img."

echo "All artifacts saved to $DEST"