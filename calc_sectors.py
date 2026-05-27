import os
import math

kernel_path = "build/kernel.bin"

size = os.path.getsize(kernel_path)
sectors = math.ceil(size / 512)

print(f"Kernel size: {size} bytes")
print(f"Required sectors: {sectors}")
