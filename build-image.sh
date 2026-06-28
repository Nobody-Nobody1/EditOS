#!/bin/sh

# Stop on errors
set -e

# Paths
KERNEL="kernel/bzImage"
ROOTFS_DIR="rootfs"
INITRAMFS="initramfs.cpio.gz"
OUTPUT_IMG="tinyos.img"

echo "[1] Creating initramfs..."
cd "$ROOTFS_DIR"
find . -print0 | cpio --null -ov --format=newc | gzip -9 > ../$INITRAMFS
cd ..

echo "[2] Creating bootable disk image..."
# Create a 64MB blank image
dd if=/dev/zero of=$OUTPUT_IMG bs=1M count=64

# Format it as ext2 (simple + tiny)
mkfs.ext2 $OUTPUT_IMG

echo "[3] Installing kernel + initramfs into image..."
# Mount the image
mkdir -p mnt
sudo mount -o loop $OUTPUT_IMG mnt

# Copy kernel and initramfs
sudo mkdir -p mnt/boot
sudo cp $KERNEL mnt/boot/vmlinuz
sudo cp $INITRAMFS mnt/boot/initramfs.cpio.gz

# Install a simple bootloader (syslinux)
sudo syslinux --install $OUTPUT_IMG

# Unmount
sudo umount mnt
rmdir mnt

echo "Done!"
echo "Boot with:"
echo "qemu-system-i386 -kernel $KERNEL -initrd $INITRAMFS"