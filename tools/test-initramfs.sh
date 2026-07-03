#!/usr/bin/env bash
set -euo pipefail

TESTDIR=test-initramfs

test_one() {
    local INITRAMFS="$1"

    echo "==> Testing initramfs: $INITRAMFS"

    rm -rf "$TESTDIR"
    mkdir -p "$TESTDIR"
    cd "$TESTDIR"

    echo "==> Extracting..."
    gzip -dc "../$INITRAMFS" | cpio -idmv --no-absolute-filenames

    echo "==> Checking required files..."
    check_exec ./init
    check_exec ./bin/sh
    check_exec ./bin/busybox || check_exec ./bin/busybox64

    cd ..
    echo "==> Done testing $INITRAMFS"
    echo
}

check_exec() {
    local p="$1"
    if [ -x "$p" ]; then
        echo "OK  : $p"
    else
        echo "FAIL: $p"
    fi
}

# Only test the unified initramfs
test_one "artifacts/initramfs.cpio.gz"