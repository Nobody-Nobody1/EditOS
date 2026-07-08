#!/bin/bash

SRC_DIR="source"
BUILD_DIR="build"
ROOTFS_DIR="../rootfs"

echo "=== EditOS Build System (Safe Mode) ==="

mkdir -p "$BUILD_DIR"

LIB_OBJECTS=""
EXECUTABLES=""

echo ""
echo "--- PASS 1: Compile all .c files into .o ---"

for cfile in "$SRC_DIR"/*.c; do
    [ -e "$cfile" ] || continue

    binname=$(basename "$cfile" .c)
    outobj="$BUILD_DIR/$binname.o"

    echo "Compiling: $cfile → $outobj"
    gcc -c "$cfile" -o "$outobj" || {
        echo "❌ Failed: $cfile"
        continue
    }

    # Detect if file contains main()
    if grep -q "main(" "$cfile"; then
        EXECUTABLES="$EXECUTABLES $binname"
    else
        LIB_OBJECTS="$LIB_OBJECTS $outobj"
    fi
done

echo ""
echo "--- PASS 2: Link executables ---"

for exe in $EXECUTABLES; do
    cfile="$SRC_DIR/$exe.c"
    outbin="$BUILD_DIR/$exe"

    folder=$(grep -m1 "// FOLDER=" "$cfile" | sed 's|// FOLDER=||')

    if [ -z "$folder" ]; then
        echo "⚠ No FOLDER tag in $cfile — skipping."
        continue
    fi

    echo "Linking EXE: $exe"
    gcc -static -o "$outbin" "$SRC_DIR/$exe.c" $LIB_OBJECTS || {
        echo "❌ Link failed: $exe"
        continue
    }

    target="$ROOTFS_DIR/$folder/$exe"

    if [ ! -d "$ROOTFS_DIR/$folder" ]; then
        echo "❌ Folder missing: $ROOTFS_DIR/$folder"
        continue
    fi

    echo "Installing: $target"
    cp "$outbin" "$target"
done

echo ""
echo "=== Build Complete ==="