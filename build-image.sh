#!/bin/bash
set -e

echo "[1] Creating initramfs..."

# Clean old initramfs files
echo "Cleaning old initramfs files..."
rm -f artifacts/initramfs-*.cpio.gz

# Create new initramfs
NEW_INITRAMFS="initramfs.cpio.gz"
find rootfs | cpio -H newc -o | gzip -9 > "$NEW_INITRAMFS"
echo "Initramfs created: $NEW_INITRAMFS"

echo "[2] Creating bootable disk image..."
dd if=/dev/zero of=tinyos.img bs=1M count=64
mkfs.ext2 -F tinyos.img

echo "[3] Installing rootfs into disk image..."

mkdir -p mnt

# Unmount if already mounted
if mountpoint -q mnt; then
    echo "mnt is already mounted — unmounting..."
    sudo umount mnt
fi

sudo mount -o loop tinyos.img mnt
sudo cp -a rootfs/* mnt/
echo "Rootfs installed."

echo "[4] Installing kernel + initramfs into image..."

LATEST_KERNEL=$(ls -t artifacts/bzImage-* 2>/dev/null | head -n 1)

if [ -z "$LATEST_KERNEL" ]; then
    echo "Error: No bzImage found in artifacts/"
    sudo umount mnt
    exit 1
fi

echo "Using kernel: $LATEST_KERNEL"
echo "Using initramfs: $NEW_INITRAMFS"

sudo mkdir -p mnt/boot
sudo cp "$LATEST_KERNEL" mnt/boot/bzImage
sudo cp "$NEW_INITRAMFS" mnt/boot/initramfs.cpio.gz

echo "[5] Installing extlinux bootloader..."

# Create syslinux directory
sudo mkdir -p mnt/boot/syslinux

# Write syslinux.cfg directly into the image
sudo tee mnt/boot/syslinux/syslinux.cfg >/dev/null <<EOF
DEFAULT editos
LABEL editos
    KERNEL /boot/bzImage
    INITRD /boot/initramfs.cpio.gz
    APPEND console=ttyS0
EOF

# Install extlinux bootloader
sudo extlinux --install mnt/boot/syslinux

# Sync to insure all filesystem writes are flushed before unmounting
sync

# Install MBR (syslinux's tiny MBR)
echo "[6] Writing Syslinux MBR..."
sudo dd if=/usr/lib/syslinux/mbr/mbr.bin of=tinyos.img conv=notrunc

sudo umount mnt

echo "[7] Build complete! Disk image is bootable."