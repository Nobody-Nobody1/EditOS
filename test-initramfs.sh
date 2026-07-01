#!/usr/bin/env bash
set -euo pipefail

INITRAMFS="${INITRAMFS_NAME:-initramfs.cpio.gz}"
TESTDIR=test-initramfs

echo "==> Testing initramfs: $INITRAMFS"

# Always operate from project root
SCRIPT_DIR="$(pwd)"

# Clean old test dir
rm -rf "$SCRIPT_DIR/$TESTDIR"
mkdir -p "$SCRIPT_DIR/$TESTDIR"

cd "$SCRIPT_DIR/$TESTDIR"

echo "==> Extracting..."
gzip -dc "$SCRIPT_DIR/$INITRAMFS" | cpio -idmv --no-absolute-filenames

echo "==> Listing top-level contents:"
ls -l

echo
echo "==> Checking required files..."

check_exec() {
    local p="$1"
    if [ -x "$p" ]; then
        echo "OK  : $p"
    else
        echo "FAIL: $p"
    fi
}

# Minimal required checks
check_exec ./init
check_exec ./bin/sh
check_exec ./bin/busybox

echo
echo "==> Directory tree (top few levels):"
find . -maxdepth 2 -type d -print

echo
echo "==> Done."