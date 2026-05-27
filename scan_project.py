import os
import re

ROOT = "."  # project root

patterns = [
    r"filesystem_init\s*\(",
    r"Initializing filesystem",
    r"sk initialized",
    r"g_entries"
]

print("=== Scanning all .c and .h files recursively ===\n")

for root, dirs, files in os.walk(ROOT):
    for fname in files:
        if fname.endswith(".c") or fname.endswith(".h"):
            path = os.path.join(root, fname)
            try:
                with open(path, "r", errors="ignore") as f:
                    text = f.read()
            except:
                continue

            for pattern in patterns:
                for match in re.finditer(pattern, text):
                    line = text.count("\n", 0, match.start()) + 1
                    print(f"{path}:{line}: {match.group(0)}")