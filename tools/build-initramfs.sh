#!/bin/bash
set -e

ROOTFS_DIR="rootfs"
OUT="${INITRAMFS_NAME:-initramfs.cpio.gz}"

cd "$ROOTFS_DIR"

# # Fix BusyBox symlinks: convert absolute host paths to local paths
# cd bin
# for f in *; do
#     if [ -L "$f" ]; then
#         target=$(readlink "$f")
#         case "$target" in
#             /*EditOS/*|/*home/*)
#                 # Replace absolute host path with local busybox64
#                 ln -sf busybox64 "$f"
#                 ;;
#         esac
#     fi
# done
# cd ..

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