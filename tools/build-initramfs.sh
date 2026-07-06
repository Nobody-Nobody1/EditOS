#!/bin/bash
set -e

ROOTFS_DIR="rootfs"
OUT="${INITRAMFS_NAME:-initramfs.cpio.gz}"

cd "$ROOTFS_DIR"

# Ensure init exists and is executable
chmod +x init

# Mark all files in userspace/bin/custom as executable
if [ -d userspace/bin/custom ]; then
    find userspace/bin/custom -type f -exec chmod +x {} +
fi

# Ensure /sbin/init points to our init script
mkdir -p sbin
ln -sf ../init sbin/init

# Ensure required directories exist
for d in proc sys dev; do
    mkdir -p "$d"
done

# Ensure /bin/sh exists and points to busybox64
ln -sf busybox64 bin/sh

# Ensure busybox applet directory exists
mkdir -p bin/busybox

# Convert init to UNIX line endings (safe fallback)
dos2unix init 2>/dev/null || true

# Build initramfs dynamically
find . -print0 | cpio --null -ov --format=newc | gzip -9 > "../$OUT"

echo "Initramfs built: $OUT"