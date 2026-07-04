#!/usr/bin/env python3
import os
import shutil

DEST = "./artifacts"

# Dictionary:
# key   = directory to search
# value = list of filenames to find inside that directory
SEARCH_MAP = {
    "kernel": [
        ".config",
        "bzImage",
        "vmlinux",
        "System.map"
    ]
}

def find_and_copy(base_dir, filename, dest_dir):
    """Search for filename inside base_dir and copy it to dest_dir."""
    for root, dirs, files in os.walk(base_dir):
        if filename in files:
            src = os.path.join(root, filename)
            shutil.copy(src, dest_dir)
            print(f"✓ Saved: {filename}")
            return True
    print(f"❌ ERROR: {filename} not found in {base_dir}")
    return False

def main():
    # Clean and recreate artifact directories
    if os.path.exists(DEST):
        shutil.rmtree(DEST)

    for key in SEARCH_MAP:
        os.makedirs(os.path.join(DEST, key), exist_ok=True)

    # Process each directory + file list
    for key, files in SEARCH_MAP.items():
        base_dir = f"./{key}"
        dest_dir = os.path.join(DEST, key)

        print(f"\n=== Searching in: {base_dir} ===")

        for filename in files:
            ok = find_and_copy(base_dir, filename, dest_dir)
            if not ok:
                exit(1)

    print("\n=== Artifact saving complete ===")

if __name__ == "__main__":
    main()