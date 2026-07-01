#!/bin/bash
set -euo pipefail

unset NEW_INITRAMFS

echo "==> Building EditOS initramfs..."

ROOTFS="rootfs"
OUT="initramfs.cpio.gz"

# Ensure required directories exist
if [ ! -d "$ROOTFS" ]; then
    echo "Error: rootfs directory not found"
    exit 1
fi

# Ensure all commands are executable
chmod -R +x "$ROOTFS/bin"
chmod -R +x "$ROOTFS/userspace/bin"

(
    cd "$ROOTFS"
    find . | cpio -H newc -o | gzip -9 > "../$OUT"
)

NEW_INITRAMFS=$OUT
export NEW_INITRAMFS