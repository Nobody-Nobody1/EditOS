SECTOR_SIZE = 512

with open("disk.img", "wb") as d:
    # 1. Boot sector (stage1)
    with open("build/stage1.bin", "rb") as f:
        s1 = f.read()
    s1 = s1.ljust(SECTOR_SIZE, b"\x00")
    d.write(s1)

    # 2. Stage2 starting at sector 2
    with open("build/stage2.bin", "rb") as f:
        s2 = f.read()
    d.write(s2)

    # Optional: pad a bit more
    d.truncate(SECTOR_SIZE * 32)