#!/bin/bash
set -e

IMG="EditOS.img"
MNT="/mnt/editos"

bash ./tools/nuke-loops.sh

echo "==> Setting up loop device..."
LOOP=$(sudo losetup -Pf --show "$IMG")

echo
echo "==> Partition table:"
sudo fdisk -l "$IMG"

echo
echo "==> Checking ESP filesystem type..."
sudo blkid "${LOOP}p2" || echo "blkid: ESP not formatted"

echo
echo "==> Attempting to mount ESP..."
sudo mkdir -p "$MNT"
if sudo mount "${LOOP}p2" "$MNT"; then
    echo "ESP mounted successfully."
else
    echo "ERROR: ESP failed to mount (not FAT32)."
    sudo losetup -d "$LOOP"
    exit 1
fi

echo
echo "==> Checking ESP contents..."
ls -R "$MNT"

echo
echo "==> Checking for BOOTX64.EFI..."
if [ -f "$MNT/EFI/BOOT/BOOTX64.EFI" ]; then
    echo "FOUND: BOOTX64.EFI"
else
    echo "MISSING: BOOTX64.EFI (UEFI will NOT boot)"
fi

echo
echo "==> Checking GRUB BIOS modules..."
if [ -d "$MNT/boot/grub/i386-pc" ]; then
    echo "FOUND: GRUB BIOS modules"
else
    echo "MISSING: GRUB BIOS modules"
fi

echo
echo "==> Checking GRUB UEFI modules..."
if [ -d "$MNT/boot/grub/x86_64-efi" ]; then
    echo "FOUND: GRUB UEFI modules"
else
    echo "MISSING: GRUB UEFI modules"
fi

echo
echo "==> Checking kernel + initramfs..."
if [ -f "$MNT/boot/vmlinux" ]; then
    echo "FOUND: kernel"
else
    echo "MISSING: kernel"
fi

if [ -f "$MNT/boot/initramfs.cpio.gz" ]; then
    echo "FOUND: initramfs"
else
    echo "MISSING: initramfs"
fi

echo
echo "==> Cleaning up..."
sudo umount "$MNT"
sudo losetup -d "$LOOP"

echo
echo "==> Diagnostic complete."