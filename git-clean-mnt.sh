#!/usr/bin/env bash
set -euo pipefail

# Remove the mnt directory safely
if [ -d "mnt" ]; then
    echo "Removing mnt directory..."
    sudo rm -rf mnt
fi

# Add all files to git
echo "Adding all files to git..."
git add .

echo "Done."