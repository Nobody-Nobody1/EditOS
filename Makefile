# EditOS Makefile
# Targets: make image, make run, make save

BUILD_SCRIPT = ./build-image.sh
SAVE_SCRIPT  = ./save-all.sh
IMAGE        = tinyos.img

# Default target
all: image

# Build the OS image
image:
	@echo "==> Building EditOS image..."
	bash $(BUILD_SCRIPT)
	@echo "==> Image build complete."

# Run EditOS in QEMU
run: $(IMAGE)
	@echo "==> Booting EditOS..."
	qemu-system-x86_64 \
        -m 512M \
        -drive file=$(IMAGE),format=raw \
        -nographic

# Save kernel artifacts (clean old ones first)
save:
	@echo "==> Cleaning old artifacts..."
	rm -rf artifacts
	mkdir -p artifacts
	@echo "==> Saving kernel artifacts..."
	bash $(SAVE_SCRIPT)
	@echo "==> Save complete."

# Clean build artifacts
clean:
	@echo "==> Cleaning build artifacts..."
	rm -f $(IMAGE)
	rm -f artifacts/initramfs-*.cpio.gz
	@echo "==> Clean complete."