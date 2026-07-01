#!/bin/bash
set -e

IMAGE="EditOS.img"

echo "[1] Creating initramfs..."

NEW_INITRAMFS="initramfs.cpio.gz"

(
    # Ensure all commands are executable
    chmod -R +x rootfs/bin
    chmod -R +x rootfs/userspace/bin
    find . | cpio -H newc -o | gzip -9 > ../$NEW_INITRAMFS
)

echo "Initramfs created: $NEW_INITRAMFS"

echo "[2] Creating bootable disk image..."
dd if=/dev/zero of=$IMAGE bs=1M count=64
mkfs.ext2 -F $IMAGE

echo "[3] Installing rootfs into disk image..."

mkdir -p mnt

# Unmount if already mounted
if mountpoint -q mnt; then
    echo "mnt is already mounted — unmounting..."
    sudo umount mnt
fi

sudo mount -o loop "$IMAGE" mnt
sudo cp -a rootfs/* mnt/
echo "Rootfs installed."

echo "[4] Installing kernel + initramfs into image..."

KERNEL="artifacts/bzImage"
INITRAMFS="$NEW_INITRAMFS"

if [ ! -f "$KERNEL" ]; then
    echo "Error: artifacts/bzImage not found!"
    sudo umount mnt
    exit 1
fi

if [ ! -f "$INITRAMFS" ]; then
    echo "Error: initramfs.cpio.gz not found in project root!"
    sudo umount mnt
    exit 1
fi

echo "Using kernel: $KERNEL"
echo "Using initramfs: $INITRAMFS"

sudo mkdir -p mnt/boot
sudo cp "$KERNEL" mnt/boot/bzImage
sudo cp "$INITRAMFS" mnt/boot/initramfs.cpio.gz

echo "[5] Installing extlinux bootloader..."

sudo mkdir -p mnt/boot/syslinux

sudo tee mnt/boot/syslinux/syslinux.cfg >/dev/null <<EOF
DEFAULT editos
LABEL editos
    KERNEL /boot/bzImage
    INITRD /boot/initramfs.cpio.gz
    APPEND console=tty0 quiet tsc=unstable
EOF

sudo extlinux --install mnt/boot/syslinux

sync

echo "[6] Writing Syslinux MBR..."
sudo dd if=/usr/lib/syslinux/mbr/mbr.bin of=$IMAGE conv=notrunc

sudo umount mnt

echo "[7] Build complete! Disk image is bootable."