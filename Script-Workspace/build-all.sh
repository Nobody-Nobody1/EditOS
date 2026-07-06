#!/bin/bash

# === EditOS Safe Auto-Compile Script ===
# Compiles C files in Script-Workspace/source/
# Places binaries in Script-Workspace/build/
# Copies binaries into rootfs/<FOLDER> (must already exist)
# No folder creation, no folder deletion.

SRC_DIR="source"
BUILD_DIR="build"
ROOTFS_DIR="../rootfs"

echo "=== EditOS Build System (Safe Mode) ==="
echo "Scanning C files in $SRC_DIR..."

mkdir -p "$BUILD_DIR"

for cfile in "$SRC_DIR"/*.c; do
    [ -e "$cfile" ] || continue

    echo ""
    echo "Processing: $cfile"

    # Extract FOLDER=... metadata
    folder=$(grep -m1 "^// FOLDER=" "$cfile" | sed 's|// FOLDER=||')

    if [ -z "$folder" ]; then
        echo "  ⚠ No FOLDER tag found — skipping."
        continue
    fi

    # Binary name = filename without .c
    binname=$(basename "$cfile" .c)
    outbin="$BUILD_DIR/$binname"

    echo "  → Compiling to: $outbin"
    gcc -static -o "$outbin" "$cfile"

    if [ $? -ne 0 ]; then
        echo "  ❌ Compile failed for $cfile"
        continue
    fi

    # Target path inside rootfs
    target="$ROOTFS_DIR/$folder/$binname"

    # Check folder exists (no auto-create)
    if [ ! -d "$ROOTFS_DIR/$folder" ]; then
        echo "  ❌ ERROR: Folder '$ROOTFS_DIR/$folder' does not exist."
        echo "     Create it manually to install this binary."
        continue
    fi

    echo "  → Installing into: $target"
    cp "$outbin" "$target"

    echo "  ✔ Installed."
done

echo ""
echo "=== Build Complete (Safe Mode) ==="