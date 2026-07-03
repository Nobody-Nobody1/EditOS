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

echo "==> Creating BusyBox symlinks (relative only)..."
cd "../${ROOTFS}/bin"

# Remove any existing applet symlinks
find . -maxdepth 1 -type l -delete

# Install applets with relative symlinks
./busybox64 --install -s .

# Force every applet symlink to be relative and correct
for applet in *; do
    # Skip the BusyBox binary itself
    if [ "$applet" = "busybox64" ]; then
        continue
    fi

    # If it's a symlink, rewrite it to be relative
    if [ -L "$applet" ]; then
        rm "$applet"
        ln -s busybox64 "$applet"
    fi
done

cd -
echo "==> BusyBox build complete!"