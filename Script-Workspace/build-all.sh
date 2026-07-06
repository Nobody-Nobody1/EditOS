#!/bin/bash

# === EditOS Auto-Compile Script ===
# Scans Script-Workspace/source/*.c
# Reads FOLDER=... metadata
# Compiles into Script-Workspace/build/
# Copies into rootfs/<FOLDER>

SRC_DIR="source"
BUILD_DIR="build"
ROOTFS_DIR="../rootfs"

echo "=== EditOS Build System ==="
echo "Scanning C files in $SRC_DIR..."

mkdir -p "$BUILD_DIR"

for cfile in "$SRC_DIR"/*.c; do
    [ -e "$cfile" ] || continue

    echo ""
    echo "Processing: $cfile"

    # Extract FOLDER=... from the first few lines
    folder=$(grep -m1 "^// FOLDER=" "$cfile" | sed 's|// FOLDER=||')

    if [ -z "$folder" ]; then
        echo "  ⚠ No FOLDER tag found — skipping."
        continue
    fi

    # Output binary name (same as file name without .c)
    binname=$(basename "$cfile" .c)
    outbin="$BUILD_DIR/$binname"

    echo "  → Compiling to: $outbin"
    gcc -static -o "$outbin" "$cfile"

    if [ $? -ne 0 ]; then
        echo "  ❌ Compile failed for $cfile"
        continue
    fi

    # Copy into rootfs
    target="$ROOTFS_DIR/$folder"
    echo "  → Installing into rootfs: $target"

    mkdir -p "$(dirname "$target")"
    cp "$outbin" "$target"

    echo "  ✔ Done."
done

echo ""
echo "=== Build Complete ==="