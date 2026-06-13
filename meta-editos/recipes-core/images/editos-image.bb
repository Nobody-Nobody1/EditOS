SUMMARY = "EditOS — a custom minimal OS built for file manipulation"
DESCRIPTION = "A lightweight Linux image for learning, experimenting, and running custom apps."
LICENSE = "MIT"

inherit core-image

IMAGE_INSTALL += " \
    packagegroup-core-boot \
    ${ROOTFS_PKGMANAGE} \
"
IMAGE_INSTALL:append = " python3 python3-pip"

//test for git repo properly working