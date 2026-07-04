#!/usr/bin/env bash
set -euo pipefail

BUSYBOX_VERSION="1.36.1"
SRC="busybox-${BUSYBOX_VERSION}"
ROOTFS="rootfs"

echo "==> Preparing BusyBox source..."
if [ ! -d "$SRC" ]; then
    wget "https://busybox.net/downloads/${SRC}.tar.bz2"
    tar xf "${SRC}.tar.bz2"
fi

cd "$SRC"

echo "==> Building BusyBox with existing .config..."
make -j"$(nproc)"

echo "==> Installing BusyBox into rootfs/bin..."
mkdir -p "../${ROOTFS}/bin"
cp busybox "../${ROOTFS}/bin/busybox64"
chmod +x "../${ROOTFS}/bin/busybox64"

echo "==> Creating BusyBox symlinks inside bin/busybox..."
cd "../${ROOTFS}/bin"

mkdir -p busybox
cd busybox

# Hardcoded minimal applet list
APPLETS="
sh
ls
cat
echo
mkdir
mknod
sleep
uname
true
false
mount
umount
mountpoint
mdev
ps
kill
pidof
cttyhack
setsid
"

# Create symlinks
for applet in $APPLETS; do
    ln -sf ../busybox64 "$applet"
done

echo "==> Creating /bin/sh..."
cd ..
ln -sf busybox64 sh

echo "==> BusyBox build complete!"