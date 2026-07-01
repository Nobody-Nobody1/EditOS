#!/bin/bash
set -e

IMAGE="${IMAGE:-EditOS.img}"
INITRAMFS="${INITRAMFS_NAME:-initramfs.cpio.gz}"
KERNEL="artifacts/bzImage"

echo "==> Building BIOS-bootable EditOS disk image"

# ------------------------------------------------------------
# 1. Create a blank disk image
# ------------------------------------------------------------
echo "[1] Creating disk image..."
dd if=/dev/zero of="$IMAGE" bs=1M count=64

# ------------------------------------------------------------
# 2. Write Syslinux MBR to the image
# ------------------------------------------------------------
echo "[2] Writing Syslinux MBR..."
dd if=/usr/lib/syslinux/mbr/mbr.bin of="$IMAGE" conv=notrunc

# ------------------------------------------------------------
# 3. Create a partition table with one bootable partition
# ------------------------------------------------------------
echo "[3] Creating partition table..."
# NOTE: This uses parted in a safe, non-interactive way.
# It creates:
#   - MBR partition table
#   - 1 partition starting at 1MB (sector 2048)
#   - Marks it bootable
parted "$IMAGE" --script mklabel msdos
parted "$IMAGE" --script mkpart primary ext2 1MiB 100%
parted "$IMAGE" --script set 1 boot on

# ------------------------------------------------------------
# 4. Map the partitions using losetup
# ------------------------------------------------------------
echo "[4] Mapping partitions..."
LOOPDEV=$(sudo losetup --find --show --partscan "$IMAGE")
PART="${LOOPDEV}p1"

# ------------------------------------------------------------
# 5. Format the partition (not the whole image!)
# ------------------------------------------------------------
echo "[5] Formatting partition..."
sudo mkfs.ext2 "$PART"

# ------------------------------------------------------------
# 6. Mount the partition
# ------------------------------------------------------------
echo "[6] Mounting partition..."
mkdir -p mnt
sudo mount "$PART" mnt

# ------------------------------------------------------------
# 7. Install rootfs
# ------------------------------------------------------------
echo "[7] Installing rootfs..."
sudo cp -a rootfs/* mnt/

# ------------------------------------------------------------
# 8. Install kernel + initramfs
# ------------------------------------------------------------
echo "[8] Installing kernel + initramfs..."
sudo mkdir -p mnt/boot
sudo cp "$KERNEL" mnt/boot/bzImage
sudo cp "$INITRAMFS" mnt/boot/"$INITRAMFS"

# ------------------------------------------------------------
# 9. Install Syslinux into the partition
# ------------------------------------------------------------
echo "[9] Installing Syslinux..."
sudo mkdir -p mnt/boot/syslinux

sudo tee mnt/boot/syslinux/syslinux.cfg >/dev/null <<EOF
DEFAULT editos
LABEL editos
    KERNEL /boot/bzImage
    INITRD /boot/$INITRAMFS
    APPEND console=tty0 quiet tsc=unstable
EOF

sudo extlinux --install --force mnt/boot/syslinux

# ------------------------------------------------------------
# 10. Cleanup
# ------------------------------------------------------------
echo "[10] Finalizing..."
sync
sudo umount mnt
sudo losetup -d "$LOOPDEV"

echo "==> EditOS image created successfully!"