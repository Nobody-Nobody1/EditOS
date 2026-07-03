#!/bin/bash
set -e

# Auto-elevate to root
if [ "$EUID" -ne 0 ]; then
    exec sudo "$0" "$@"
fi

IMAGE="EditOS.img"
SIZE_MB=128

SYSLINUX_CFG_CONTENT=$(cat <<EOF
DEFAULT editos
PROMPT 0
TIMEOUT 50

LABEL editos
    KERNEL vmlinuz64
    INITRD initramfs.cpio.gz
    APPEND console=tty0
EOF
)

echo "=== Building EditOS Hybrid BIOS+UEFI Image ==="

# ------------------------------------------------------------
# 1. Create raw disk image
# ------------------------------------------------------------
rm -f "$IMAGE"
dd if=/dev/zero of="$IMAGE" bs=1M count=$SIZE_MB

# ------------------------------------------------------------
# 2. Partition disk (MBR + FAT32 ESP + ext2 root)
# ------------------------------------------------------------
parted "$IMAGE" --script mklabel msdos
parted "$IMAGE" --script mkpart primary fat32 1MiB 64MiB
parted "$IMAGE" --script mkpart primary ext2 64MiB 100%
parted "$IMAGE" --script set 1 boot on

# Map partitions
LOOP=$(losetup --find --show "$IMAGE")
partprobe "$LOOP"

ESP="${LOOP}p1"
ROOT="${LOOP}p2"

# ------------------------------------------------------------
# 3. Format partitions
# ------------------------------------------------------------
mkfs.vfat "$ESP"
mkfs.ext2 "$ROOT"

# ------------------------------------------------------------
# 4. Mount partitions
# ------------------------------------------------------------
mkdir -p mnt/esp mnt/root
mount "$ESP" mnt/esp
mount "$ROOT" mnt/root

# ------------------------------------------------------------
# 5. Install Syslinux MBR (BIOS)
# ------------------------------------------------------------
dd if=/usr/lib/syslinux/mbr/mbr.bin of="$IMAGE" conv=notrunc

# ------------------------------------------------------------
# 6. Install Syslinux BIOS bootloader
# ------------------------------------------------------------
syslinux --install "$ESP"

# BIOS Syslinux modules
mkdir -p mnt/esp/syslinux
cp artifacts/syslinux/*.c32 mnt/esp/syslinux/

# BIOS config (relative paths!)
echo "$SYSLINUX_CFG_CONTENT" > mnt/esp/syslinux/syslinux.cfg

# ------------------------------------------------------------
# 7. Install kernel + initramfs for BOTH BIOS and UEFI
# ------------------------------------------------------------

# UEFI location
mkdir -p mnt/esp/EFI/BOOT
cp artifacts/kernel/bzImage64 mnt/esp/EFI/BOOT/vmlinuz64
cp artifacts/initramfs.cpio.gz mnt/esp/EFI/BOOT/initramfs.cpio.gz

# BIOS location (Syslinux BIOS loads from syslinux/)
cp artifacts/kernel/bzImage64 mnt/esp/syslinux/vmlinuz64
cp artifacts/initramfs.cpio.gz mnt/esp/syslinux/initramfs.cpio.gz

# ------------------------------------------------------------
# 8. Copy root filesystem
# ------------------------------------------------------------
cp -r rootfs/* mnt/root/

# ------------------------------------------------------------
# 9. Install Syslinux UEFI loader
# ------------------------------------------------------------
cp artifacts/uefi/BOOTX64.EFI mnt/esp/EFI/BOOT/
cp artifacts/uefi/ldlinux.e64 mnt/esp/EFI/BOOT/

# UEFI Syslinux needs the same .c32 modules
cp artifacts/syslinux/*.c32 mnt/esp/EFI/BOOT/

# UEFI Syslinux config (relative paths!)
echo "$SYSLINUX_CFG_CONTENT" > mnt/esp/EFI/BOOT/syslinux.cfg

# Copy ldlinux.sys for UEFI (but KEEP the BIOS copy in ESP root)
cp mnt/esp/ldlinux.sys mnt/esp/EFI/BOOT/

# ------------------------------------------------------------
# 10. Cleanup
# ------------------------------------------------------------
sync
umount mnt/esp
umount mnt/root
losetup -d "$LOOP"

# Fix ownership so QEMU can open the image
if [ -n "$SUDO_USER" ]; then
    chown "$SUDO_USER":"$SUDO_USER" "$IMAGE"
fi

echo "=== EditOS Hybrid Image Built Successfully: $IMAGE ==="