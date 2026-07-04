#!/bin/bash
set -euo pipefail

OUT="EditOS-portable.zip"
STAGE="/tmp/editos-portable-stage-$$"
USER_NAME=$(whoami)

echo "=== EditOS Portable ZIP Creator ==="

echo "Creating staging directory..."
rm -rf "$STAGE"
mkdir -p "$STAGE"

echo "Fixing ownership to $USER_NAME..."
sudo chown -R "$USER_NAME" .

echo "Copying project into staging directory (atomic snapshot)..."

rsync -a \
    --exclude "mnt/" \
    --exclude "mnt/*" \
    --exclude "busybox-1.36.1/include/config/" \
    --exclude "busybox-1.36.1/include/generated/" \
    --exclude "busybox-1.36.1/_build/" \
    --exclude "busybox-1.36.1/*.o" \
    --exclude "busybox-1.36.1/*.cmd" \
    --exclude "busybox-1.36.1/*.d" \
    --exclude "busybox-1.36.1/*.a" \
    --exclude "busybox-1.36.1/*.so" \
    --exclude "busybox-1.36.1/busybox" \
    --exclude "kernel/64-bit/linux-6.6.7-64/" \
    --exclude "syslinux-6.03/gnu-efi/gnu-efi-3.0/x86_64/" \
    --exclude "syslinux-6.03/gnu-efi/gnu-efi-3.0/ia32/" \
    --exclude "syslinux-6.03/gnu-efi/gnu-efi-3.0/apps/" \
    --exclude "syslinux-6.03/gnu-efi/gnu-efi-3.0/lib/" \
    . "$STAGE"

echo "Counting files..."
TOTAL=$(find "$STAGE" -type f | wc -l)
COUNT=0

echo "Total files: $TOTAL"
rm -f "$OUT"

echo "Creating portable EditOS ZIP..."

# Build ZIP with progress indicator
find "$STAGE" -type f | while read FILE; do
    COUNT=$((COUNT + 1))
    PERCENT=$((COUNT * 100 / TOTAL))
    REMAINING=$((TOTAL - COUNT))
    echo "\r[%3d%%] %d processed, %d remaining" "$PERCENT" "$COUNT" "$REMAINING"

    # Add file to ZIP (store symlinks as symlinks)
    zip -y "$OUT" "$FILE" >/dev/null
done

echo
echo "Cleaning up staging directory..."
rm -rf "$STAGE"

echo "=== Done. Created $OUT ==="