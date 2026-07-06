#!/usr/bin/env python3
import os
import shutil

DEST = "./artifacts"

SEARCH_MAP = {
    "kernel": [
        ".config",
        "bzImage",
        "vmlinux",
        "System.map"
    ]
}

def find_and_copy(base_dir, filename, dest_dir):
    for root, dirs, files in os.walk(base_dir):
        if filename in files:
            src = os.path.join(root, filename)
            shutil.copy(src, dest_dir)
            print(f"✓ Saved: {filename}")
            return True
    print(f"❌ ERROR: {filename} not found in {base_dir}")
    return False

def main():
    if os.path.exists(DEST):
        shutil.rmtree(DEST)

    os.makedirs(os.path.join(DEST, "kernel"), exist_ok=True)
    os.makedirs(os.path.join(DEST, "syslinux"), exist_ok=True)

    print("\n=== Searching in: ./kernel ===")
    for filename in SEARCH_MAP["kernel"]:
        ok = find_and_copy("./kernel", filename, "./artifacts/kernel")
        if not ok:
            exit(1)

    print("\n=== Artifact saving complete ===")

if __name__ == "__main__":
    main()