SUMMARY = "EditOS — a custom minimal OS built for file manipulation"
DESCRIPTION = "A lightweight Linux image for learning, experimenting, and running custom apps."
LICENSE = "MIT"

inherit core-image

EXTRA_IMAGE_FEATURES += "debug-tweaks"

IMAGE_INSTALL:append = " \
    packagegroup-core-boot \
    ${ROOTFS_PKGMANAGE} \
    python3 \
    python3-pip \
    xserver-xorg \
    xinit \
    python3-tkinter \
"

IMAGE_INSTALL:append = " editos-gui "
