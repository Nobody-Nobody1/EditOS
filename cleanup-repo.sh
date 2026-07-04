#!/usr/bin/env bash
set -euo pipefail

REMOTE_URL="https://github.com/Nobody-Nobody1/EditOS.git"
BRANCH="main"

echo "=== EditOS Git Cleanup Script ==="

# Ensure git-filter-repo is installed
if ! command -v git-filter-repo >/dev/null 2>&1; then
    echo "Installing git-filter-repo..."
    sudo apt update
    sudo apt install -y git-filter-repo
fi

echo "Scanning for files >100MB..."
LARGE_FILES=$(git ls-files | while read f; do
    if [ -f "$f" ]; then
        SIZE=$(stat -c%s "$f")
        if [ "$SIZE" -gt 104857600 ]; then
            echo "$f"
        fi
    fi
done)

if [ -z "$LARGE_FILES" ]; then
    echo "No large files found. Nothing to clean."
else
    echo "Large files detected:"
    echo "$LARGE_FILES"
fi

echo "Adding large files to .gitignore..."
for f in $LARGE_FILES; do
    echo "$f" >> .gitignore
done

echo "Removing large files from index..."
for f in $LARGE_FILES; do
    git rm --cached -f "$f" || true
done

echo "Committing removal..."
git add .gitignore || true
git commit -m "Remove large files and add to .gitignore" || true

echo "Rewriting history to remove large files..."
for f in $LARGE_FILES; do
    git filter-repo --force --path "$f" --invert-paths
done

echo "Ensuring remote exists..."
git remote remove origin 2>/dev/null || true
git remote add origin "$REMOTE_URL"

echo "Force pushing cleaned history..."
git push origin "$BRANCH" --force

echo "=== Cleanup complete. GitHub will now accept your repo. ==="