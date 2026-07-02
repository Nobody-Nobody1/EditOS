#!/bin/bash
set -euo pipefail

INITRAMFS_NAME="${INITRAMFS_NAME:-initramfs.cpio.gz}"

echo "==> Building unified EditOS initramfs..."

mkdir -p initramfs
cp -a rootfs/* initramfs/

# Use BusyBox 32-bit (works for BIOS)
cp rootfs/bin/busybox initramfs/bin/busybox

# Init script
cat > initramfs/init << 'EOF'
#!/bin/sh
mount -t proc proc /proc
mount -t sysfs sysfs /sys
exec /bin/busybox sh
EOF

chmod +x initramfs/init

# Pack it
cd initramfs
find . | cpio -H newc -o | gzip > "../$INITRAMFS_NAME"
cd ..

echo "==> Unified initramfs saved as $INITRAMFS_NAME"