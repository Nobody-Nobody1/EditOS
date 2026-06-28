#!/bin/bash

# Where to save everything (safe for GitHub)
DEST="./mnt"
mkdir -p "$DEST"

# Search for kernel source directory
KERNEL_SRC=""

# Look for directories containing a Linux kernel Makefile
while IFS= read -r makefile; do
    dir=$(dirname "$makefile")

    # Check for .config and arch/x86/boot/bzImage inside the same directory
    if [ -f "$dir/.config" ] && [ -f "$dir/arch/x86/boot/bzImage" ]; then
        KERNEL_SRC="$dir"
        break
    fi
done < <(grep -rl "Linux kernel" "$HOME" 2>/dev/null)

# Stop if not found
if [ -z "$KERNEL_SRC" ]; then
    echo "Error: Could not autodetect kernel source directory."
    exit 1
fi

echo "Detected kernel source: $KERNEL_SRC"

# Kernel artifacts
CONFIG_FILE="$KERNEL_SRC/.config"
KERNEL_IMAGE="$KERNEL_SRC/arch/x86/boot/bzImage"

# Timestamp
TS=$(date +%Y%m%d-%H%M%S)

# Save config
cp "$CONFIG_FILE" "$DEST/kernel-config-$TS.txt"

# Save kernel image
cp "$KERNEL_IMAGE" "$DEST/kernel-$TS.img"

echo "Saved kernel config and kernel image to $DEST"