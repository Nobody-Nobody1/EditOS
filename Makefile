# EditOS Makefile — Cross‑Platform QEMU

IMAGE = EditOS.img
BUSYBOX_SCRIPT = ./tools/build-busybox-32.sh
INITRAMFS_NAME = initramfs.cpio.gz

UNAME_S := $(shell uname -s)
WSL := $(shell grep -i microsoft /proc/version 2>/dev/null)

# Platform detection
ifeq ($(UNAME_S),Linux)
	QEMU = qemu-system-i386
else
	QEMU = qemu-system-i386.exe
endif

# Base QEMU command (shared by run + debug)
QEMU_CMD = $(QEMU) \
	-m 512M \
	-drive file=$(IMAGE),format=raw \
	-vga std \
	-display sdl

# Default target
all: full

# Builds BusyBox
.PHONY: busybox
busybox:
	@echo "==> Building BusyBox..."
	@bash $(BUSYBOX_SCRIPT)

# Builds initramfs
.PHONY: initramfs
initramfs:
	@bash ./tools/build-initramfs.sh

# Builds image
.PHONY: image
image: initramfs
	@IMAGE=$(IMAGE) bash ./tools/build-image.sh

# Test initramfs
.PHONY: testinitramfs
testinitramfs: initramfs
	@echo "==> Testing initramfs..."
	@INITRAMFS_NAME=$(INITRAMFS_NAME) bash ./tools/test-initramfs.sh

# Run normally
.PHONY: run
run: $(IMAGE)
	@echo "==> Running EditOS using QEMU: $(QEMU)"
	$(QEMU_CMD)

# Debug for use with gdb
.PHONY: debug
debug: $(IMAGE)
	@echo "==> Starting EditOS in QEMU debug mode..."
	$(QEMU_CMD) -S -s

# Clean the image
.PHONY: clean
clean:
	@echo "==> Cleaning image and initramfs"
	@rm -f $(IMAGE)
	@rm -f $(INITRAMFS_NAME)

# Save everything
.PHONY: save
save:
	@bash ./tools/save-all.sh

# Full pipeline
.PHONY: full
full:
	@$(MAKE) -s save
	@$(MAKE) -s clean
	@$(MAKE) -s image