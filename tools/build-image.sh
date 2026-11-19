#!/bin/bash
set -e

IMAGE="${IMAGE:-EditOS.img}"
INITRAMFS="${INITRAMFS_NAME:-initramfs.cpio.gz}"
KERNEL="artifacts/kernel/bzImage"

echo "==> Building BIOS-bootable EditOS disk image"

# 1. Create disk image
dd if=/dev/zero of="$IMAGE" bs=1M count=64

# 2. Write system-provided Syslinux MBR
echo "[2] Writing Syslinux MBR..."
sudo dd if=/usr/lib/syslinux/mbr/mbr.bin of="$IMAGE" conv=notrunc

# 3. Partition table
parted "$IMAGE" --script mklabel msdos
parted "$IMAGE" --script mkpart primary ext2 1MiB 100%
parted "$IMAGE" --script set 1 boot on

# 4. Attach loop + mapper partitions
LOOP=$(sudo losetup --find --show "$IMAGE")
sudo kpartx -av "$LOOP"
PART="/dev/mapper/$(basename "$LOOP")p1"

# 5. Format ext2
sudo mkfs.ext2 "$PART"

# 6. Mount
mkdir -p mnt
sudo mount "$PART" mnt

# 7. Rootfs
sudo cp -a rootfs/* mnt/

# 8. Kernel + initramfs
sudo mkdir -p mnt/boot
sudo cp "$KERNEL" mnt/boot/bzImage
sudo cp "$INITRAMFS" mnt/boot/"$INITRAMFS"

# 9. Dynamic Syslinux install
echo "[9] Installing Syslinux dynamically..."

sudo mkdir -p mnt/boot/syslinux

# Copy matching modules from system installation
sudo cp /usr/lib/syslinux/modules/bios/*.c32 mnt/boot/syslinux/

# Create config
sudo tee mnt/boot/syslinux/syslinux.cfg >/dev/null <<EOF
UI menu.c32
MENU TITLE EditOS Boot Menu
TIMEOUT 50
DEFAULT gui

LABEL gui
    MENU LABEL EditOS (GUI Mode)
    KERNEL /boot/bzImage
    INITRD /boot/initramfs.cpio.gz
    APPEND console=ttyS0 mode=gui video=vesafb:off vga=0x318 quiet

LABEL cli
    MENU LABEL EditOS (CLI Mode)
    KERNEL /boot/bzImage
    INITRD /boot/initramfs.cpio.gz
    APPEND console=tty0 mode=cli
EOF

# Install bootloader using system extlinux
sudo extlinux --install mnt/boot/syslinux

# 10. Cleanup
sync
sudo umount mnt
sudo kpartx -dv "$LOOP"
sudo losetup -d "$LOOP"

echo "==> EditOS BIOS image created successfully!"
