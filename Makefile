# EditOS Makefile
# Stable targets: busybox, build, run, save, testinitramfs, clean, full, userspace

IMAGE = tinyos.img
BUSYBOX_DIR = busybox-1.36.1
BUSYBOX_SCRIPT = ./build-busybox-32.sh

# Default target
all: build

# -------------------------------
# Build BusyBox (32-bit static)
# -------------------------------
.PHONY: busybox
busybox:
	@echo "==> Building BusyBox..."
	bash $(BUSYBOX_SCRIPT)
	@echo "==> BusyBox build complete."

# -------------------------------
# Build the OS disk image
# -------------------------------
.PHONY: image
image: busybox
	@echo "==> Building EditOS image..."
	bash ./build-image.sh
	@echo "==> Image build complete."

# -------------------------------
# Run EditOS in Windows QEMU
# -------------------------------
.PHONY: run
run: $(IMAGE)
	@echo "==> Booting EditOS using Windows QEMU..."

	WIN_CMD="/mnt/c/Users/$(USER)/EditOS/run_qemu.cmd"

	@if [ ! -f $(WIN_CMD) ]; then \
        echo "ERROR: run_qemu.cmd not found at:"; \
        echo "  $(WIN_CMD)"; \
        echo "Create run_qemu.cmd inside your Windows home directory."; \
        exit 1; \
	fi

	$(WIN_CMD) "\\\\wsl$\\Ubuntu\\home\\bibha\\EditOS\\tinyos.img"

# -------------------------------
# Save kernel artifacts
# -------------------------------
.PHONY: save
save:
	@echo "==> Saving kernel artifacts..."
	bash ./save-all.sh
	@echo "==> Save complete."

# -------------------------------
# Test initramfs
# -------------------------------
.PHONY: testinitramfs
testinitramfs:
	@echo "==> Testing initramfs..."
	bash ./test-initramfs.sh
	@echo "==> Test complete."

# -------------------------------
# Clean build artifacts
# -------------------------------
.PHONY: clean
clean:
	@echo "==> Cleaning build artifacts..."
	rm -f $(IMAGE)
	rm -f artifacts/initramfs-*.cpio.gz
	@echo "==> Clean complete."

# -------------------------------
# Full pipeline: BusyBox → Image → Test → Run
# -------------------------------
.PHONY: full
full:
	@echo "==> Running full EditOS build pipeline..."
	$(MAKE) busybox
	$(MAKE) testinitramfs
	$(MAKE) image
	$(MAKE) run
	@echo "==> Full pipeline complete."

# -------------------------------
# Build userspace (Python, SDL2, apps)
# -------------------------------
.PHONY: userspace
userspace:
	@echo "==> Building userspace..."
	$(MAKE) -C userspace all
	@echo "==> Userspace build complete."