#!/usr/bin/env bash
set -euo pipefail

ROOTFS="rootfs"
OUT="initramfs.cpio.gz"

echo "==> Building initramfs from $ROOTFS"

if [ ! -d "$ROOTFS" ]; then
    echo "ERROR: rootfs directory not found!"
    exit 1
fi

# Check for /init
if [ ! -f "$ROOTFS/init" ]; then
    echo "ERROR: $ROOTFS/init is missing!"
    exit 1
fi

# Check for busybox
if [ ! -f "$ROOTFS/bin/busybox" ]; then
    echo "ERROR: $ROOTFS/bin/busybox is missing!"
    exit 1
fi

# Build initramfs
echo "==> Creating initramfs..."
cd "$ROOTFS"
find . -print0 | cpio --null -ov --format=newc | gzip -9 > "../$OUT"
cd ..

echo "==> Done. initramfs size:"
ls -lh "$OUT"