#!/bin/bash
set -e


ROOTFS_DIR="rootfs"
OUT="${INITRAMFS_NAME:-initramfs.cpio.gz}"

cd "$ROOTFS_DIR"

# Ensure init exists and is executable
chmod +x init

# Ensure everything in userspace/bin/custom exists and is executable
chmod +x userspace/bin/custom/*

# Ensure /sbin/init points to our init script
mkdir -p sbin
ln -sf ../init sbin/init

# Make sure the proper directories exist
mkdir -p proc
mkdir -p sys
mkdir -p dev

# Ensure /bin/sh exists and points to busybox64
ln -sf busybox64 bin/sh

# Ensure busybox applet symlinks directory is included in PATH
# (Your init script already sets PATH, but this ensures the directory exists)
mkdir -p bin/busybox

# Convert init to UNIX line endings (just in case)
dos2unix init 2>/dev/null || true

# Build initramfs
find . -print0 | cpio --null -ov --format=newc | gzip -9 > "../$OUT"