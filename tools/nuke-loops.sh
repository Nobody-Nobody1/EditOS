#!/bin/bash
set -e

echo "==> Detecting all loop-mounted filesystems..."
LOOP_MOUNTS=$(mount | grep -E 'loop[0-9]+' | awk '{print $1}')

if [ -z "$LOOP_MOUNTS" ]; then
    echo "No loop-mounted filesystems found."
else
    echo "==> Unmounting loop-mounted filesystems..."
    for dev in $LOOP_MOUNTS; do
        echo "Unmounting $dev"
        sudo umount -f "$dev" 2>/dev/null || true
    done
fi

echo "==> Detaching ALL loop devices..."
sudo losetup -D

echo "==> Checking for leftovers..."
mount | grep -E 'loop[0-9]+' && echo "WARNING: Some loop mounts remain." || echo "All loop devices cleaned."