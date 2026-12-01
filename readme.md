## System Requirements

Minimum Boot RAM:
54 MB

Recommended RAM:
128 MB+

Idle Memory Usage:
~16 MB

Memory Testing Results

24 MB   ❌
32 MB   ❌
48 MB   ❌
52 MB   ❌ Kernel panic during mount
53 MB   ❌
54 MB   ✅
56 MB   ✅
64 MB   ✅
512 MB  ✅

## Host Testing Environment

Host OS:
Windows 11 + WSL2

Distribution:
Ubuntu 24.04 LTS

Virtualization:
QEMU 8.2.2

## Supported Boot Modes

✅ BIOS Boot (Syslinux)
✅ CLI Mode
✅ GUI Mode

## Core Components

Kernel:
Linux 6.6.7

Bootloader:
Syslinux 6.04

Userspace:
BusyBox 1.36.1

Architecture:
x86_64

## Project Goals

EditOS is a lightweight operating system focused on:

- Learning operating system development
- Maintaining a small footprint
- Fast startup times
- Low memory usage
- Simple system organization
- Potential recovery/rescue environment use