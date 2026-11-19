This is used for verifying installation

which flex
which bison
which cpio
which parted
which kpartx
which extlinux
which qemu-system-x86_64
find /usr/share -name "OVMF*.fd" 2>/dev/null

make help prints out further help

Host:
- Windows 11 + WSL2
- Ubuntu 24.04 LTS
- QEMU 8.2.2

Known to boot:
- BIOS mode
- Syslinux menu
- EditOS GUI
- EditOS CLI