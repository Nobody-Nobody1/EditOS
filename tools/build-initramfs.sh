#!/bin/bash
set -e


ROOTFS_DIR="rootfs"
OUT="artifacts/${INITRAMFS_NAME:-initramfs.cpio.gz}"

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

# Build initramfs
find . -print0 | cpio --null -ov --format=newc | gzip -9 > "../$OUT"