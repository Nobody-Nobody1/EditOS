#!/usr/bin/env bash
set -euo pipefail

IMG="EditOS.img"
SIZE_MB=128
MNT="/mnt/editos"

# Paths to your kernel + initramfs
KERNEL_BZIMAGE="artifacts/kernel/bzImage"
INITRAMFS="artifacts/initramfs.cpio.gz"
GRUB_CFG="artifacts/grub/grub.cfg"

echo "==> Creating empty disk image..."
dd if=/dev/zero of="$IMG" bs=1M count="$SIZE_MB"

echo "==> Partitioning (MBR + single Linux partition)..."
parted "$IMG" --script mklabel msdos
parted "$IMG" --script mkpart primary ext2 1MiB 100%

echo "==> Attaching loop device..."
LOOP=$(sudo losetup -Pf --show "$IMG")
sleep 1
sudo partprobe "$LOOP"
sleep 1

echo "==> Formatting root partition as ext2..."
sudo mkfs.ext2 "${LOOP}p1"

echo "==> Mounting root partition..."
sudo mkdir -p "$MNT"
sudo mount "${LOOP}p1" "$MNT"

echo "==> Creating directory layout..."
sudo mkdir -p "$MNT/boot"

echo "==> Copying kernel and initramfs..."
sudo cp "$KERNEL_BZIMAGE" "$MNT/boot/vmlinux"
sudo cp "$INITRAMFS" "$MNT/boot/initramfs.cpio.gz"

echo "==> Installing BIOS GRUB..."
sudo grub-install \
  --target=i386-pc \
  --boot-directory="$MNT/boot" \
  "$LOOP"

echo "==> Installing GRUB config..."
sudo cp "$GRUB_CFG" "$MNT/boot/grub/grub.cfg"

echo "==> Cleaning up..."
sudo umount "$MNT"
sudo losetup -d "$LOOP"

echo "==> Done. EditOS.img is BIOS-only and boots via GRUB."