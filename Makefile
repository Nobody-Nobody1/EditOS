# =========================================================
# EditOS Hybrid BIOS+UEFI Makefile
# =========================================================

IMAGE = EditOS.img

BUSYBOX_SCRIPT_32 = ./tools/build-busybox-32.sh
BUSYBOX_SCRIPT_64 = ./tools/build-busybox-64.sh

INITRAMFS = initramfs.cpio.gz
IMAGE_SCRIPT = ./tools/build-image-hybrid.sh

UNAME_S := $(shell uname -s)
WSL := $(shell grep -i microsoft /proc/version 2>/dev/null)

# ---------------------------------------------------------
# QEMU — use x86_64 so UEFI works
# ---------------------------------------------------------
ifeq ($(UNAME_S),Linux)
	QEMU = qemu-system-x86_64
else
	QEMU = qemu-system-x86_64.exe
endif

QEMU_CMD = $(QEMU) \
	-m 512M \
	-drive file=$(IMAGE),format=raw \
	-vga std \
	-display sdl

# =========================================================
# 1. BusyBox (32-bit + 64-bit)
# =========================================================

rootfs/bin/busybox:
	@echo "==> Building BusyBox (32-bit)..."
	@bash $(BUSYBOX_SCRIPT_32)

rootfs/bin/busybox64:
	@echo "==> Building BusyBox (64-bit)..."
	@bash $(BUSYBOX_SCRIPT_64)

.PHONY: busybox
busybox: rootfs/bin/busybox rootfs/bin/busybox64

# =========================================================
# 2. Unified Initramfs
# =========================================================

.PHONY: initramfs
initramfs: busybox
	@INITRAMFS_NAME=$(INITRAMFS) bash ./tools/build-initramfs.sh

# =========================================================
# 3. Hybrid BIOS+UEFI Image
# =========================================================

.PHONY: image
image: initramfs
	@IMAGE=$(IMAGE) \
	  INITRAMFS=$(INITRAMFS) \
	  bash $(IMAGE_SCRIPT)

# =========================================================
# 4. Test initramfs
# =========================================================

.PHONY: testinitramfs
testinitramfs: initramfs
	@echo "==> Testing initramfs..."
	@INITRAMFS_NAME=$(INITRAMFS) bash ./tools/test-initramfs.sh

# =========================================================
# 5. Run EditOS
# =========================================================

.PHONY: run
run: image
	@echo "==> Running EditOS using QEMU: $(QEMU)"
	$(QEMU_CMD)

# =========================================================
# 6. Debug mode
# =========================================================

.PHONY: debug
debug: image
	@echo "==> Starting EditOS in QEMU debug mode..."
	$(QEMU_CMD) -S -s

# =========================================================
# 7. Clean
# =========================================================

.PHONY: clean
clean:
	@echo "==> Cleaning image and initramfs"
	@rm -f $(IMAGE)
	@rm -f $(INITRAMFS)

# =========================================================
# 8. Save
# =========================================================

.PHONY: save
save:
	@bash ./tools/save-all.sh

# =========================================================
# 9. Full pipeline
# =========================================================

.PHONY: full
full:
	@$(MAKE) -s save
	@$(MAKE) -s clean
	@$(MAKE) -s busybox
	@$(MAKE) -s initramfs
	@$(MAKE) -s image