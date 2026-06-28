#!/usr/bin/env bash
set -euo pipefail

INITRAMFS=${1:-initramfs.cpio.gz}
TESTDIR=test-initramfs

echo "==> Testing initramfs: $INITRAMFS"

# Clean old test dir
rm -rf "$TESTDIR"
mkdir -p "$TESTDIR"
cd "$TESTDIR"

# Extract initramfs
echo "==> Extracting..."
gzip -dc "../$INITRAMFS" | cpio -idmv --no-absolute-filenames

echo "==> Listing top-level contents:"
ls -l

echo
echo "==> Checking required paths and files..."

check_path() {
    local p="$1"
    if [ -e "$p" ]; then
        echo "OK  : $p exists"
    else
        echo "FAIL: $p missing"
    fi
}

check_exec() {
    local p="$1"
    if [ -x "$p" ]; then
        echo "OK  : $p is executable"
    else
        if [ -e "$p" ]; then
            echo "FAIL: $p exists but is not executable"
        else
            echo "FAIL: $p missing"
        fi
    fi
}

# Core init paths
check_exec ./init
check_exec ./bin/sh
check_exec ./sbin/init

# Busybox sanity
check_exec ./bin/busybox
if [ -e ./bin/busybox ]; then
    echo "==> busybox file info:"
    file ./bin/busybox || true
fi

echo
echo "==> Directory tree (top few levels):"
find . -maxdepth 3 -type d -print

echo
echo "==> Done. If any FAIL lines appeared above, fix your initramfs build."
