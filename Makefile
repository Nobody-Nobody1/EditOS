# EditOS Makefile — Cross‑Platform QEMU

IMAGE = EditOS.img
BUSYBOX_SCRIPT = ./build-busybox-32.sh

UNAME_S := $(shell uname -s)
WSL := $(shell grep -i microsoft /proc/version 2>/dev/null)

# Base QEMU command (shared by run + debug)
QEMU_CMD = $(QEMU) \
	-m 512M \
	-drive file=$(IMAGE),format=raw \
	-vga std \
	-display sdl

# Platform detection
ifeq ($(UNAME_S),Linux)
    # WSL → use Linux QEMU (not Windows) 
    # Native Linux since it also uses Linux QEMU
    QEMU = qemu-system-i386
else
    # Native Windows (Git Bash / MSYS)
    QEMU = qemu-system-i386.exe
endif

# Default target
all: full

# Builds BusyBox
.PHONY: busybox
busybox:
	@echo "==> Building BusyBox..."
	bash $(BUSYBOX_SCRIPT)

# Builds Image
.PHONY: image
image:
	@echo "==> Building EditOS image..."
	bash ./build-image.sh

# Test initramfs by creating a test-initramfs directory to see what is inside
.PHONY: testinitramfs
testinitramfs:
	@echo "==> Testing initramfs..."
	bash ./test-initramfs.sh

# Run normally
.PHONY: run
run: $(IMAGE)
	@echo "==> Running EditOS using QEMU: $(QEMU)"
	$(QEMU_CMD)

# Debug for use with gbd
.PHONY: debug
debug: $(IMAGE)
	@echo "==> Starting EditOS in QEMU debug mode..."
	$(QEMU_CMD) -S -s

# Clean the image
.PHONY: clean
clean:
	@echo "==> Cleaning image"
	rm -f $(IMAGE)

# Saves by going to $HOME/linux-* and project directory
.PHONY: save
save:
	@echo "==> Saving bzImage, kernel.img, kernel-config.txt, vmlinux, System.map"
	bash ./save-all.sh

# Full pipeline for all of them in order
.PHONY: full
full:
	$(MAKE) save
	$(MAKE) clean
	$(MAKE) testinitramfs
	$(MAKE) image