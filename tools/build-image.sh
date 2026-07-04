#!/usr/bin/env bash
set -euo pipefail

IMG="EditOS.img"
SIZE_MB=64
MNT="/mnt/editos"

bash ./tools/nuke-loops.sh

echo "==> Creating ${SIZE_MB}MB EditOS disk image..."
dd if=/dev/zero of="$IMG" bs=1M count="$SIZE_MB"

echo "==> Partitioning image (GPT + BIOS Boot + ESP)..."
ESP_END=$(( SIZE_MB / 2 ))   # end of ESP in MiB

parted "$IMG" --script mklabel gpt

# BIOS Boot Partition (1 MiB, EF02)
parted "$IMG" --script mkpart primary 1MiB 2MiB
parted "$IMG" --script set 1 bios_grub on

# ESP Partition (FAT32)
parted "$IMG" --script mkpart ESP fat32 2MiB ${ESP_END}MiB
parted "$IMG" --script set 2 esp on

echo "==> Setting up loop device..."
LOOP=$(sudo losetup -Pf --show "$IMG")

echo "==> Waiting for kernel to expose partitions..."
sleep 1
sudo partprobe "$LOOP"
sleep 1

echo "==> Formatting ESP as FAT32..."
sudo mkfs.vfat -F 32 "${LOOP}p2"

echo "==> Mounting ESP..."
sudo mkdir -p "$MNT"
sudo mount "${LOOP}p2" "$MNT"

echo "==> Copying kernel + initramfs..."
sudo mkdir -p "$MNT/boot"
sudo cp artifacts/kernel/bzImage "$MNT/boot/vmlinux"
sudo cp artifacts/initramfs.cpio.gz "$MNT/boot/initramfs.cpio.gz"

echo "==> Installing GRUB for BIOS..."
sudo grub-install \
  --target=i386-pc \
  --boot-directory="$MNT/boot" \
  "$LOOP"

echo "==> Installing GRUB for UEFI..."
sudo grub-install \
  --target=x86_64-efi \
  --efi-directory="$MNT" \
  --boot-directory="$MNT/boot" \
  --removable \
  --no-nvram

echo "==> Creating GRUB config..."
sudo mkdir -p "$MNT/boot/grub"
sudo tee "$MNT/boot/grub/grub.cfg" >/dev/null << 'EOF'
set timeout=0

menuentry "EditOS" {
    linux /boot/vmlinux quiet
    initrd /boot/initramfs.cpio.gz
}
EOF

echo "==> Finalizing..."
sudo umount "$MNT"
sudo losetup -d "$LOOP"

echo "==> EditOS.img ready (GRUB BIOS + UEFI hybrid boot)"