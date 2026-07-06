#!/usr/bin/env bash
set -euo pipefail

echo "=== EditOS Artifact Saver (Python-driven) ==="

python3 ./tools/save-all.py

echo "=== Checking for system-installed OVMF ==="

# Ensure artifacts/edk2 directory exists
mkdir -p artifacts/edk2

# Known OVMF locations across major distros
declare -a OVMF_PATHS=(
    "/usr/share/OVMF/OVMF_CODE_4M.fd"
    "/usr/share/OVMF/OVMF_CODE.fd"
)

cp "/usr/share/OVMF/OVMF_CODE_4M.fd" artifacts/edk2/OVMF_CODE.fd


FOUND_OVMF=""
for path in "${OVMF_PATHS[@]}"; do
    if [ -f "$path" ]; then
        FOUND_OVMF="$path"
        break
    fi
done

if [ -n "$FOUND_OVMF" ]; then
    echo "==> Found OVMF at: $FOUND_OVMF"
    echo "==> Copying OVMF_CODE.fd into artifacts/edk2/"
    cp "$FOUND_OVMF" artifacts/edk2/OVMF_CODE.fd
else
    echo "WARNING: No system OVMF installation found."
    echo "Using existing artifacts/edk2/OVMF_CODE.fd (if present)."
fi

echo "==> Regenerating OVMF_VARS.fd"
rm -f artifacts/edk2/OVMF_VARS.fd
dd if=/dev/zero of=artifacts/edk2/OVMF_VARS.fd bs=1M count=4

echo "==> Ensuring grub directory exists"
mkdir -p ./artifacts/grub

echo "==> Creating grub.cfg"
cat > ./artifacts/grub/grub.cfg <<'EOF'
menuentry "EditOS" {
    linux /boot/vmlinux quiet splash
    initrd /boot/initramfs.cpio.gz
}
EOF

echo "=== All artifacts saved successfully ==="