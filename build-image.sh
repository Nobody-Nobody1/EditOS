#!/bin/bash
set -e

echo "[1] Creating initramfs..."

# Delete older initramfs files
echo "Cleaning old initramfs files..."
rm -f artifacts/initramfs-*.cpio.gz

# Create new initramfs
NEW_INITRAMFS="artifacts/initramfs-$(date +%Y%m%d-%H%M%S).cpio.gz"
find rootfs | cpio -H newc -o | gzip -9 > "$NEW_INITRAMFS"

LATEST_INITRAMFS="$NEW_INITRAMFS"
echo "Initramfs created: $LATEST_INITRAMFS"

echo "[2] Creating bootable disk image..."
dd if=/dev/zero of=tinyos.img bs=1M count=64
mkfs.ext2 -F tinyos.img

echo "[3] Installing rootfs into disk image..."

# Ensure mount directory exists
mkdir -p mnt

# If mnt is already mounted, unmount it
if mountpoint -q mnt; then
    echo "mnt is already mounted — unmounting..."
    sudo umount mnt
fi

sudo mount -o loop tinyos.img mnt
sudo cp -a rootfs/* mnt/
sudo umount mnt
echo "Rootfs installed."

echo "[4] Installing kernel + initramfs into image..."

LATEST_KERNEL=$(ls -t artifacts/bzImage-* 2>/dev/null | head -n 1)

if [ -z "$LATEST_KERNEL" ]; then
    echo "Error: No bzImage found in artifacts/"
    exit 1
fi

echo "Using kernel: $LATEST_KERNEL"
echo "Using initramfs: $LATEST_INITRAMFS"

sudo mount -o loop tinyos.img mnt
sudo mkdir -p mnt/boot
sudo cp "$LATEST_KERNEL" mnt/boot/bzImage
sudo cp "$LATEST_INITRAMFS" mnt/boot/initramfs.cpio.gz
sudo umount mnt

echo "[5] Build complete!"