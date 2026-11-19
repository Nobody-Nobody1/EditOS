# =========================================================
# EditOS Makefile
# =========================================================

IMAGE = EditOS.img

BUSYBOX_SCRIPT_64 = ./tools/build-busybox-64.sh

INITRAMFS = initramfs.cpio.gz
IMAGE_SCRIPT = ./tools/build-image.sh

UNAME_S := $(shell uname -s)

# ---------------------------------------------------------
# QEMU binary
# ---------------------------------------------------------
ifeq ($(UNAME_S),Linux)
	QEMU64 = qemu-system-x86_64
else
	QEMU64 = qemu-system-x86_64.exe
endif

# Shared QEMU flags (UEFI image)
QEMU_FLAGS = -m 512M -drive file=$(IMAGE),format=raw -vga std -display sdl

# =========================================================
# 0. Kernel build (64-bit)
# =========================================================

KERNEL_DIR = ./kernel/64-bit/linux-6.6.7-64

.PHONY: kernel
kernel:
	@echo "==> Building 64-bit kernel in $(KERNEL_DIR)"
	@if [ ! -d "$(KERNEL_DIR)" ]; then \
		echo "❌ ERROR: Kernel directory not found at $(KERNEL_DIR)"; \
		exit 1; \
	fi
	@cd "$(KERNEL_DIR)" && make -j$$(nproc)
	@echo "✓ Kernel build complete"
	@$(MAKE) -s save


# =========================================================
# 1. BusyBox (64-bit only)
# =========================================================

.PHONY: busybox
busybox:
	@bash $(BUSYBOX_SCRIPT_64)

# =========================================================
# 2. Unified Initramfs
# =========================================================

.PHONY: initramfs
initramfs:
	@INITRAMFS_NAME=$(INITRAMFS) sudo bash ./tools/build-initramfs.sh

# =========================================================
# 3. EditOS Image
# =========================================================

.PHONY: image
image: clean initramfs
	bash ./tools/nuke-loops.sh
	@IMAGE=$(IMAGE) \
		INITRAMFS=$(INITRAMFS) \
		sudo bash $(IMAGE_SCRIPT)
		@sudo chown $(USER):$(USER) $(IMAGE)
		@sudo chmod 644 $(IMAGE)


# =========================================================
# 4. Test initramfs (direct kernel+initrd)
# =========================================================

.PHONY: testinitramfs
testinitramfs: initramfs
	@echo "==> Testing initramfs..."
	@INITRAMFS_NAME=$(INITRAMFS) bash ./tools/test-initramfs.sh

# =========================================================
# 5. Run EditOS (UEFI mode)
# =========================================================

.PHONY: run-uefi
run-uefi:
	@./tools/run.sh uefi

# =========================================================
# 5b. Run EditOS (BIOS mode)
# =========================================================

.PHONY: run-bios
run-bios:
	@./tools/run.sh bios

# =========================================================
# 6. Debug Initramfs
# =========================================================

.PHONY: debug
debug:
	@echo "Running in: $(shell pwd)"
	$(QEMU64) \
	  -m 512M \
	  -kernel artifacts/kernel/bzImage \
	  -initrd initramfs.cpio.gz \
	  -serial stdio \
	  -append "console=ttyS0"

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
	@$(MAKE) -s kernel
	@$(MAKE) -s busybox
	@$(MAKE) -s save
	@$(MAKE) -s clean
	@$(MAKE) -s initramfs
	@$(MAKE) -s testinitramfs
	@$(MAKE) -s image
	@$(MAKE) -s run-bios
# uefi will be added later

.PHONY: deps
deps:
	sudo apt update && sudo apt install -y \
    build-essential \
    gcc \
    make \
    flex \
    bison \
    bc \
    cpio \
    parted \
    kpartx \
    dosfstools \
    e2fsprogs \
    mtools \
    syslinux \
    syslinux-common \
    extlinux \
    ovmf \
    qemu-system-x86 \
    qemu-utils \
    libssl-dev \
    libelf-dev \
    libncurses-dev \
    pkg-config \
    xz-utils \
    unzip \
    wget \
    curl

.PHONY: save-configs

save-configs:
	cp kernel/64-bit/linux-6.6.7-64/.config configs/linux.config
	cp busybox-1.36.1/.config configs/busybox.config

.PHONY: restore-configs

restore-configs:
	cp configs/linux.config kernel/64-bit/linux-6.6.7-64/.config
	cp configs/busybox.config busybox-1.36.1/.config

.PHONY: help

help:
	@echo "EditOS Build Targets"
	@echo ""
	@echo "Setup:"
	@echo "  make deps             Install host dependencies"
	@echo ""
	@echo "Build:"
	@echo "  make kernel           Build Linux kernel"
	@echo "  make busybox          Build BusyBox"
	@echo "  make initramfs        Build initramfs"
	@echo "  make image            Build bootable EditOS image"
	@echo "  make full             Run complete build pipeline"
	@echo ""
	@echo "Run:"
	@echo "  make run-bios         Run EditOS in BIOS mode"
	@echo "  make run-uefi         Run EditOS in UEFI mode"
	@echo "  make debug            Boot kernel + initramfs directly"
	@echo ""
	@echo "Artifacts:"
	@echo "  make save             Save kernel artifacts and OVMF files"
	@echo "  make clean            Remove image and initramfs"
	@echo ""
	@echo "Configuration:"
	@echo "  make save-configs     Save current Linux and BusyBox configs"
	@echo "  make restore-configs  Restore Linux and BusyBox configs"