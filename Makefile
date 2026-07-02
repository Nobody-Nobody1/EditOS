# =========================================================
# EditOS Hybrid BIOS+UEFI Makefile
# =========================================================

IMAGE = EditOS.img

BUSYBOX_SCRIPT_64 = ./tools/build-busybox-64.sh

INITRAMFS = initramfs.cpio.gz
IMAGE_SCRIPT = ./tools/build-image-hybrid.sh

UNAME_S := $(shell uname -s)

# ---------------------------------------------------------
# QEMU binaries (BIOS + UEFI)
# ---------------------------------------------------------
ifeq ($(UNAME_S),Linux)
	QEMU64 = qemu-system-x86_64
else
	QEMU64 = qemu-system-x86_64.exe
endif

# Shared QEMU flags
QEMU_FLAGS = -m 512M -drive file=$(IMAGE),format=raw -vga std -display sdl

# =========================================================
# 1. BusyBox (64-bit only)
# =========================================================

# Build BusyBox only if busybox64 is missing
rootfs/bin/busybox64:
	@echo "==> BusyBox binary missing, rebuilding..."
	@bash $(BUSYBOX_SCRIPT_64)

# BusyBox target depends on the binary, so it won't rebuild unless needed
.PHONY: busybox
busybox: rootfs/bin/busybox64
	@echo "==> BusyBox already built."

# =========================================================
# 2. Unified Initramfs
# =========================================================

.PHONY: initramfs
initramfs: busybox
	@INITRAMFS_NAME=$(INITRAMFS) sudo bash ./tools/build-initramfs.sh

# =========================================================
# 3. Hybrid BIOS+UEFI Image
# =========================================================

.PHONY: image
image: initramfs
	@IMAGE=$(IMAGE) \
	  INITRAMFS=$(INITRAMFS) \
	  sudo bash $(IMAGE_SCRIPT)

# =========================================================
# 4. Test initramfs
# =========================================================

.PHONY: testinitramfs
testinitramfs: initramfs
	@echo "==> Testing initramfs..."
	@INITRAMFS_NAME=$(INITRAMFS) bash ./tools/test-initramfs.sh

# =========================================================
# 5. Run EditOS (manual BIOS / UEFI selection)
# =========================================================

.PHONY: run-bios
run-bios:
	@echo "==> Running EditOS in BIOS mode (64-bit kernel)"
	$(QEMU64) $(QEMU_FLAGS)

.PHONY: run-uefi
run-uefi:
	@echo "==> Running EditOS in UEFI mode (64-bit kernel)"
	$(QEMU64) $(QEMU_FLAGS) \
	  -bios artifacts/ovmf/OVMF_CODE_4M.fd \
	  -drive file=artifacts/ovmf/OVMF_VARS_4M.fd,format=raw,if=pflash

# =========================================================
# 6. Debug modes (manual BIOS / UEFI selection)
# =========================================================

.PHONY: debug-bios
debug-bios: image
	@echo "==> Debugging EditOS in BIOS mode..."
	$(QEMU64) $(QEMU_FLAGS) -S -s

.PHONY: debug-uefi
debug-uefi: image
	@echo "==> Debugging EditOS in UEFI mode..."
	$(QEMU64) $(QEMU_FLAGS) -S -s \
	  -bios artifacts/ovmf/OVMF_CODE_4M.fd \
	  -drive file=artifacts/ovmf/OVMF_VARS_4M.fd,format=raw,if=pflash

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
	@$(MAKE) -s initramfs
	@$(MAKE) -s testinitramfs
	@$(MAKE) -s image