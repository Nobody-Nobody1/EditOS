#!/usr/bin/env bash
set -euo pipefail

BUSYBOX_VERSION="1.36.1"
SRC="busybox-${BUSYBOX_VERSION}"
ROOTFS="rootfs/bin"

echo "==> Installing 32-bit toolchain..."
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install -y gcc-multilib libc6-dev-i386 libncurses5-dev:i386 libncursesw5-dev:i386

echo "==> Downloading BusyBox source..."
if [ ! -d "$SRC" ]; then
    wget https://busybox.net/downloads/${SRC}.tar.bz2
    tar xf ${SRC}.tar.bz2
fi

cd "$SRC"

echo "==> Configuring BusyBox..."
make distclean
make defconfig

# Enable static binary
sed -i 's/# CONFIG_STATIC is not set/CONFIG_STATIC=y/' .config

# Essential shell + init
sed -i 's/# CONFIG_SH is not set/CONFIG_SH=y/' .config
sed -i 's/# CONFIG_ASH is not set/CONFIG_ASH=y/' .config
sed -i 's/# CONFIG_INIT is not set/CONFIG_INIT=y/' .config

# Enable mount + mkdir + mdev
sed -i 's/# CONFIG_MOUNT is not set/CONFIG_MOUNT=y/' .config
sed -i 's/# CONFIG_FEATURE_MOUNT_HELPERS is not set/CONFIG_FEATURE_MOUNT_HELPERS=y/' .config
sed -i 's/# CONFIG_FEATURE_MOUNT_VERBOSE is not set/CONFIG_FEATURE_MOUNT_VERBOSE=y/' .config

sed -i 's/# CONFIG_MKDIR is not set/CONFIG_MKDIR=y/' .config

sed -i 's/# CONFIG_MDEV is not set/CONFIG_MDEV=y/' .config
sed -i 's/# CONFIG_FEATURE_MDEV_CONF is not set/CONFIG_FEATURE_MDEV_CONF=y/' .config

# Disable broken networking applet (tc)
sed -i 's/CONFIG_TC=y/# CONFIG_TC is not set/' .config

echo "==> Building BusyBox (32-bit)..."
make CC="gcc -m32" CFLAGS="-m32" LDFLAGS="-m32"

echo "==> Verifying architecture..."
file busybox
if ! file busybox | grep -q "ELF 32-bit"; then
    echo "ERROR: BusyBox is NOT 32-bit. Build failed."
    exit 1
fi

echo "==> Installing BusyBox into rootfs..."
cp busybox "../${ROOTFS}/busybox"
chmod +x "../${ROOTFS}/busybox"
ln -sf busybox "../${ROOTFS}/sh"

# Create /sbin/init symlink
mkdir -p ../rootfs/sbin
ln -sf ../init ../rootfs/sbin/init

cd ..

echo "==> Building initramfs..."
cd rootfs
find . -print0 | cpio --null -ov --format=newc | gzip -9 > ../initramfs.cpio.gz
cd ..

echo "==> Done. initramfs size:"
ls -lh initramfs.cpio.gz

echo "==> BusyBox 32-bit build complete!"