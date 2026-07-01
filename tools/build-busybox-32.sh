#!/usr/bin/env bash
set -euo pipefail

BUSYBOX_VERSION="1.36.1"
SRC="busybox-${BUSYBOX_VERSION}"
ROOTFS="rootfs"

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
sed -i 's/CONFIG_STATIC=n/CONFIG_STATIC=y/' .config

# Essential shell + init
sed -i 's/# CONFIG_SH is not set/CONFIG_SH=y/' .config
sed -i 's/# CONFIG_ASH is not set/CONFIG_ASH=y/' .config
sed -i 's/# CONFIG_INIT is not set/CONFIG_INIT=y/' .config
sed -i 's/CONFIG_INIT=n/CONFIG_INIT=y/' .config

# -------------------------------
# Enable mount + helpers (all forms)
# -------------------------------
for opt in \
    CONFIG_MOUNT \
    CONFIG_FEATURE_MOUNT_HELPERS \
    CONFIG_FEATURE_MOUNT_VERBOSE \
    CONFIG_FEATURE_MOUNT_LOOP \
    CONFIG_FEATURE_MOUNT_LABEL
do
    sed -i "s/# $opt is not set/$opt=y/" .config
    sed -i "s/$opt=n/$opt=y/" .config
done

# -------------------------------
# Enable mkdir
# -------------------------------
sed -i 's/# CONFIG_MKDIR is not set/CONFIG_MKDIR=y/' .config
sed -i 's/CONFIG_MKDIR=n/CONFIG_MKDIR=y/' .config

# -------------------------------
# Enable mdev + mdev.conf
# -------------------------------
sed -i 's/# CONFIG_MDEV is not set/CONFIG_MDEV=y/' .config
sed -i 's/CONFIG_MDEV=n/CONFIG_MDEV=y/' .config

sed -i 's/# CONFIG_FEATURE_MDEV_CONF is not set/CONFIG_FEATURE_MDEV_CONF=y/' .config
sed -i 's/CONFIG_FEATURE_MDEV_CONF=n/CONFIG_FEATURE_MDEV_CONF=y/' .config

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
mkdir -p "../${ROOTFS}/bin"
cp busybox "../${ROOTFS}/bin/busybox"
chmod +x "../${ROOTFS}/bin/busybox"

# -------------------------------
# Create ALL BusyBox applet symlinks
# -------------------------------
echo "==> Creating BusyBox symlinks..."
cd "../${ROOTFS}/bin"
./busybox --install -s .
cd -

# -------------------------------
# Create /sbin/init symlink
# -------------------------------
mkdir -p "../${ROOTFS}/sbin"
ln -sf ../init "../${ROOTFS}/sbin/init"

cd ..

echo "==> Building initramfs..."
cd rootfs
find . -print0 | cpio --null -ov --format=newc | gzip -9 > ../initramfs.cpio.gz
cd ..

echo "==> Done. initramfs size:"
ls -lh initramfs.cpio.gz

echo "==> BusyBox 32-bit build complete!"