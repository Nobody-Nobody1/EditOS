#!/bin/bash
set -euo pipefail

INITRAMFS="${INITRAMFS_NAME:-initramfs.cpio.gz}"

echo "==> Building EditOS initramfs..."

ROOTFS="rootfs"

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
    find . | cpio -H newc -o | gzip -9 > "../$INITRAMFS"
)