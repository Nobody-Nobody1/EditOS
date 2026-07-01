#!/bin/sh
#
# pkg-build.sh — Build-time package installer for EditOS
# ------------------------------------------------------
# This tool modifies the *rootfs directory* on the build machine.
# It never runs inside EditOS itself.
#

ROOTFS="./rootfs"
PKGDIR="$ROOTFS/pkgs"
DB="$ROOTFS/var/lib/editos/packages.txt"
MANIFESTS="$ROOTFS/var/lib/editos/manifests"

# Ensure metadata directories exist
mkdir -p "$MANIFESTS"
mkdir -p "$(dirname "$DB")"

# Ensure package database exists
touch "$DB"

cmd="$1"
pkg="$2"

case "$cmd" in
    add)
        if [ -z "$pkg" ]; then
            echo "Usage: pkg-build add <package>"
            exit 1
        fi

        TARBALL="$PKGDIR/$pkg.tar.gz"

        if [ ! -f "$TARBALL" ]; then
            echo "ERROR: Package tarball not found: $TARBALL"
            exit 1
        fi

        echo "==> Installing package: $pkg"

        # Extract package contents into rootfs
        tar -xzf "$TARBALL" -C "$ROOTFS"

        # Extract manifest into metadata directory
        tar -xzf "$TARBALL" manifest.txt -O > "$MANIFESTS/$pkg.txt"

        # Add package to database
        echo "$pkg" >> "$DB"

        echo "==> Package '$pkg' installed successfully."
        ;;

    remove)
        if [ -z "$pkg" ]; then
            echo "Usage: pkg-build remove <package>"
            exit 1
        fi

        MAN="$MANIFESTS/$pkg.txt"

        if [ ! -f "$MAN" ]; then
            echo "ERROR: Package not installed: $pkg"
            exit 1
        fi

        echo "==> Removing package: $pkg"

        # Remove files listed in manifest
        while read FILE; do
            rm -f "$ROOTFS/$FILE"
        done < "$MAN"

        # Remove from database
        grep -v "^$pkg$" "$DB" > "$DB.tmp"
        mv "$DB.tmp" "$DB"

        # Remove manifest
        rm -f "$MAN"

        echo "==> Package '$pkg' removed successfully."
        ;;

    list)
        echo "==> Installed packages:"
        cat "$DB"
        ;;

    *)
        echo "EditOS pkg-build"
        echo "Usage:"
        echo "  pkg-build add <package>"
        echo "  pkg-build remove <package>"
        echo "  pkg-build list"
        ;;
esac