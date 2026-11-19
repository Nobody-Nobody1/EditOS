This is the command to install all required tools to build the kernel, busybox, the image itself and to run it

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

This is used for verifying installation

which flex
which bison
which cpio
which parted
which kpartx
which extlinux
which qemu-system-x86_64
find /usr/share -name "OVMF*.fd" 2>/dev/null