#!/bin/bash

set -e

INITRAMFS="initramfs.cpio.gz"

echo "==> Testing initramfs: $INITRAMFS"

# 1. Check file exists
if [ ! -f "$INITRAMFS" ]; then
    echo "ERROR: $INITRAMFS not found!"
    exit 1
fi

# 2. Extract into a temporary directory
TESTDIR=$(mktemp -d)
echo "==> Extracting into $TESTDIR"
gzip -dc "$INITRAMFS" | (cd "$TESTDIR" && cpio -id --quiet)

echo "==> Contents of initramfs:"
ls -l "$TESTDIR"

# 3. Check for /init
echo
if [ ! -f "$TESTDIR/init" ]; then
    echo "ERROR: /init is missing!"
    exit 1
fi

# 4. Check permissions
echo "==> Checking /init permissions..."
INIT_PERM=$(stat -c "%a" "$TESTDIR/init")
INIT_OWNER=$(stat -c "%U:%G" "$TESTDIR/init")

echo "Permissions: $INIT_PERM"
echo "Owner: $INIT_OWNER"

if [ "$INIT_PERM" != "755" ]; then
    echo "ERROR: /init must be 755 (rwxr-xr-x)"
fi

if [ "$INIT_OWNER" != "$USER:$USER" ]; then
    echo "WARNING: /init is not owned by $USER:$USER"
fi

# 5. Check BusyBox
echo
echo "==> Checking BusyBox..."
if [ ! -f "$TESTDIR/bin/busybox" ]; then
    echo "ERROR: busybox missing!"
else
    BB_PERM=$(stat -c "%a" "$TESTDIR/bin/busybox")
    echo "busybox permissions: $BB_PERM"
fi

# 6. Check /bin/sh symlink
echo
echo "==> Checking /bin/sh..."
if [ -L "$TESTDIR/bin/sh" ]; then
    echo "/bin/sh is a symlink -> $(readlink "$TESTDIR/bin/sh")"
else
    echo "ERROR: /bin/sh is not a symlink!"
fi

# 7. Check for Windows CRLF in /init
echo
echo "==> Checking for CRLF line endings..."
if grep -q $'\r' "$TESTDIR/init"; then
    echo "WARNING: /init contains CRLF line endings!"
else
    echo "/init line endings OK"
fi

echo
echo "==> Initramfs test complete."