# EditOS Makefile — Cross‑Platform QEMU

IMAGE = EditOS.img
BUSYBOX_SCRIPT = ./tools/build-busybox-32.sh
INITRAMFS_NAME = initramfs.cpio.gz

UNAME_S := $(shell uname -s)
WSL := $(shell grep -i microsoft /proc/version 2>/dev/null)

ifeq ($(UNAME_S),Linux)
    QEMU = qemu-system-i386
else
    QEMU = qemu-system-i386.exe
endif

QEMU_CMD = $(QEMU) \
    -m 512M \
    -drive file=$(IMAGE),format=raw \
    -vga std \
    -display sdl

all: full

# ---------------------------------------------------------
# 1. BusyBox — only rebuild if busybox binary is missing
# ---------------------------------------------------------
rootfs/bin/busybox:
	@echo "==> Building BusyBox..."
	@bash $(BUSYBOX_SCRIPT)

.PHONY: busybox
busybox: rootfs/bin/busybox

# ---------------------------------------------------------
# 2. initramfs — depends on BusyBox being present
# ---------------------------------------------------------
.PHONY: initramfs
initramfs: rootfs/bin/busybox
	@INITRAMFS_NAME=$(INITRAMFS_NAME) bash ./tools/build-initramfs.sh

# ---------------------------------------------------------
# 3. image — depends on initramfs
# ---------------------------------------------------------
.PHONY: image
image: initramfs
	@IMAGE=$(IMAGE) INITRAMFS=$(INITRAMFS_NAME) bash ./tools/build-image.sh

# ---------------------------------------------------------
# 4. test initramfs — depends on initramfs
# ---------------------------------------------------------
.PHONY: testinitramfs
testinitramfs: initramfs
	@echo "==> Testing initramfs..."
	@INITRAMFS_NAME=$(INITRAMFS_NAME) bash ./tools/test-initramfs.sh

# ---------------------------------------------------------
# 5. run — depends on image
# ---------------------------------------------------------
.PHONY: run
run: image
	@echo "==> Running EditOS using QEMU: $(QEMU)"
	$(QEMU_CMD)

# ---------------------------------------------------------
# 6. debug — depends on image
# ---------------------------------------------------------
.PHONY: debug
debug: image
	@echo "==> Starting EditOS in QEMU debug mode..."
	$(QEMU_CMD) -S -s

# ---------------------------------------------------------
# 7. clean
# ---------------------------------------------------------
.PHONY: clean
clean:
	@echo "==> Cleaning image and initramfs"
	@rm -f $(IMAGE)
	@rm -f $(INITRAMFS_NAME)

# ---------------------------------------------------------
# 8. save
# ---------------------------------------------------------
.PHONY: save
save:
	@bash ./tools/save-all.sh

# ---------------------------------------------------------
# 9. full pipeline
# ---------------------------------------------------------
.PHONY: full
full:
	@$(MAKE) -s save
	@$(MAKE) -s clean
	@$(MAKE) -s image

# ---------------------------------------------------------
# 10. Package installation using pkg-build
# ---------------------------------------------------------

.PHONY: pkg
pkg:
	@if [ -z "$(PKG)" ]; then \
    	echo "ERROR: No package specified. Use: make pkg PKG=<name>"; \
    	exit 1; \
    fi
	@echo "==> Installing package: $(PKG)"
	@bash tools/pkg-build.sh add $(PKG)

.PHONY: pkg-remove
pkg-remove:
	@if [ -z "$(PKG)" ]; then \
    	echo "ERROR: No package specified. Use: make pkg-remove PKG=<name>"; \
    	exit 1; \
	fi
	@echo "==> Removing package: $(PKG)"
	@bash tools/pkg-build.sh remove $(PKG)

.PHONY: pkg-list
pkg-list:
	@echo "==> Installed packages:"
	@bash tools/pkg-build.sh list

.PHONY: readme
readme:
	@bash ./generate-readme.sh