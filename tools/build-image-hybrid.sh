#!/bin/bash
set -e

IMAGE="${IMAGE:-EditOS.img}"
INITRAMFS="${INITRAMFS:-initramfs.cpio.gz}"

# Unified 64-bit kernel
KERNEL64="artifacts/kernel/bzImage64"

echo "==> Building Hybrid BIOS+UEFI EditOS disk image"

# ------------------------------------------------------------
# 1. Create a larger disk image (128 MB)
# ------------------------------------------------------------
echo "[1] Creating disk image..."
dd if=/dev/zero of="$IMAGE" bs=1M count=128

# ------------------------------------------------------------
# 2. Write Syslinux MBR (for BIOS)
# ------------------------------------------------------------
echo "[2] Writing Syslinux MBR..."
dd if=/usr/lib/syslinux/mbr/mbr.bin of="$IMAGE" conv=notrunc

# ------------------------------------------------------------
# 3. Create partition table
# ------------------------------------------------------------
echo "[3] Creating partition table..."
parted "$IMAGE" --script mklabel msdos

# Partition 1: BIOS + rootfs
parted "$IMAGE" --script mkpart primary ext2 1MiB 64MiB
parted "$IMAGE" --script set 1 boot on

# Partition 2: UEFI ESP
parted "$IMAGE" --script mkpart primary fat32 64MiB 100%

# ------------------------------------------------------------
# 4. Map partitions
# ------------------------------------------------------------
echo "[4] Mapping partitions..."
LOOPDEV=$(sudo losetup --find --show --partscan "$IMAGE")
PART1="${LOOPDEV}p1"
PART2="${LOOPDEV}p2"

# ------------------------------------------------------------
# 5. Format partitions
# ------------------------------------------------------------
echo "[5] Formatting partitions..."
sudo mkfs.ext2 "$PART1"
sudo mkfs.vfat "$PART2"

# ------------------------------------------------------------
# 6. Mount BIOS/rootfs partition
# ------------------------------------------------------------
echo "[6] Mounting partition 1..."
mkdir -p mnt
sudo mount "$PART1" mnt

# ------------------------------------------------------------
# 7. Install shared rootfs
# ------------------------------------------------------------
echo "[7] Installing rootfs..."
sudo cp -a rootfs/* mnt/

# ------------------------------------------------------------
# 8. Install unified 64-bit kernel + initramfs (BIOS)
# ------------------------------------------------------------
echo "[8] Installing BIOS kernel (64-bit unified)..."
sudo mkdir -p mnt/boot
sudo cp "$KERNEL64" mnt/boot/bzImage64
sudo cp "$INITRAMFS" mnt/boot/initramfs.cpio.gz

# ------------------------------------------------------------
# 9. Install Syslinux (BIOS)
# ------------------------------------------------------------
echo "[9] Installing Syslinux..."
sudo mkdir -p mnt/boot/syslinux
sudo cp artifacts/syslinux/*.c32 mnt/boot/syslinux/

sudo tee mnt/boot/syslinux/syslinux.cfg >/dev/null <<EOF
UI menu.c32
MENU TITLE EditOS Boot Menu
TIMEOUT 50
DEFAULT gui

LABEL gui
    MENU LABEL EditOS (64-bit BIOS GUI)
    KERNEL /boot/bzImage64
    INITRD /boot/initramfs.cpio.gz
    APPEND console=tty0 mode=gui

LABEL cli
    MENU LABEL EditOS (64-bit BIOS CLI)
    KERNEL /boot/bzImage64
    INITRD /boot/initramfs.cpio.gz
    APPEND console=tty0 mode=cli
EOF

sudo extlinux --install --force mnt/boot/syslinux

# ------------------------------------------------------------
# 10. Mount UEFI partition
# ------------------------------------------------------------
echo "[10] Mounting partition 2..."
mkdir -p efimnt
sudo mount "$PART2" efimnt

# ------------------------------------------------------------
# 11. Install unified 64-bit kernel + initramfs (UEFI)
# ------------------------------------------------------------
echo "[11] Installing UEFI kernel..."
sudo mkdir -p efimnt/boot
sudo cp "$KERNEL64" efimnt/boot/bzImage64
sudo cp "$INITRAMFS" efimnt/boot/initramfs.cpio.gz

# ------------------------------------------------------------
# 12. Install GRUB for UEFI
# ------------------------------------------------------------
echo "[12] Installing GRUB for UEFI..."
sudo mkdir -p efimnt/EFI/BOOT
sudo cp artifacts/uefi/BOOTX64.EFI efimnt/EFI/BOOT/BOOTX64.EFI

sudo mkdir -p efimnt/EFI/EditOS
sudo tee efimnt/EFI/EditOS/grub.cfg >/dev/null <<EOF
set timeout=3

menuentry "EditOS (64-bit UEFI GUI)" {
    linux /boot/bzImage64 console=tty0 mode=gui
    initrd /boot/initramfs.cpio.gz
}

menuentry "EditOS (64-bit UEFI CLI)" {
    linux /boot/bzImage64 console=tty0 mode=cli
    initrd /boot/initramfs.cpio.gz
}
EOF

# ------------------------------------------------------------
# 13. Cleanup
# ------------------------------------------------------------
echo "[13] Finalizing..."
sync
sudo umount mnt
sudo umount efimnt
sudo losetup -d "$LOOPDEV"

echo "==> Hybrid BIOS+UEFI EditOS image created successfully!"