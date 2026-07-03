#!/bin/bash
set -e

ROOTFS_DIR="rootfs"
OUT="artifacts/${INITRAMFS_NAME:-initramfs.cpio.gz}"

cd "$ROOTFS_DIR"

# Ensure init exists and is executable
chmod +x init

# Ensure /sbin/init points to our init script
mkdir -p sbin
ln -sf ../init sbin/init

# Ensure BusyBox applets are executable
chmod -R +x bin
chmod -R +x userspace/bin 2>/dev/null || true

# Build initramfs
find . -print0 | cpio --null -ov --format=newc | gzip -9 > "../$OUT"