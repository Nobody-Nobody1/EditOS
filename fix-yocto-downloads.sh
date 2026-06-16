#!/bin/bash

DOWNLOADS="$HOME/yocto-downloads"

echo "Scanning for corrupted Yocto downloads…"

# 1. Remove all .lock files (incomplete downloads)
find "$DOWNLOADS" -type f -name "*.lock" -print -delete

# 2. Remove zero‑byte files (failed downloads)
find "$DOWNLOADS" -type f -size 0 -print -delete

# 3. Remove any tarballs that fail to extract
for f in "$DOWNLOADS"/*.{tar.gz,tar.xz,tar.bz2,zip}; do
    [ -e "$f" ] || continue
    echo "Testing $f…"
    case "$f" in
        *.tar.gz) tar -tzf "$f" >/dev/null 2>&1 ;;
        *.tar.xz) tar -tJf "$f" >/dev/null 2>&1 ;;
        *.tar.bz2) tar -tjf "$f" >/dev/null 2>&1 ;;
        *.zip) unzip -t "$f" >/dev/null 2>&1 ;;
    esac

    if [ $? -ne 0 ]; then
        echo "❌ Corrupted: $f"
        rm "$f"
    fi
done

echo "Done. You can now run ./build-editos again."