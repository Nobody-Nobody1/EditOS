# EditOS Makefile — Cross‑Platform QEMU

IMAGE = tinyos.img
BUSYBOX_SCRIPT = ./build-busybox-32.sh

UNAME_S := $(shell uname -s)
WSL := $(shell grep -i microsoft /proc/version 2>/dev/null)

# Platform detection
ifeq ($(UNAME_S),Linux)
    # WSL → use Linux QEMU (not Windows) 
    # Native Linux since it also uses Linux QEMU
    QEMU = qemu-system-x86_64
    IMAGE_PATH = tinyos.img

else
    # Native Windows (Git Bash / MSYS)
    QEMU = qemu-system-x86_64.exe
    IMAGE_PATH = tinyos.img
endif

# Default target
all: build

# BusyBox
.PHONY: busybox
busybox:
	@echo "==> Building BusyBox..."
	bash $(BUSYBOX_SCRIPT)

# Image
.PHONY: image
image: busybox
	@echo "==> Building EditOS image..."
	bash ./build-image.sh

# Run
.PHONY: run
run: $(IMAGE)
	@echo "==> Running EditOS using QEMU: $(QEMU)"
	$(QEMU) \
        -m 512M \
        -drive file=$(IMAGE_PATH),format=raw \
        -vga std \
        -display sdl

# Clean
.PHONY: clean
clean:
	rm -f $(IMAGE)
	rm -f artifacts/initramfs-*.cpio.gz

# Full pipeline
.PHONY: full
full:
	$(MAKE) busybox
	$(MAKE) testinitramfs
	$(MAKE) image
	$(MAKE) run

# Userspace
.PHONY: userspace
userspace:
	$(MAKE) -C userspace all