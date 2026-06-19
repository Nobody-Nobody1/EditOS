SUMMARY = "EditOS GUI"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=3b83ef96387f14655fc854ddc3c6bd57"

SRC_URI = "file://editos-gui.py \
           file://editos-gui.service \
           file://LICENSE \
"

S = "${WORKDIR}"

inherit systemd

SYSTEMD_SERVICE:${PN} = "editos-gui.service"
SYSTEMD_AUTO_ENABLE = "enable"

do_install() {
    install -d ${D}/usr/bin
    install -m 0755 editos-gui.py ${D}/usr/bin/editos-gui

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/editos-gui.service ${D}${systemd_system_unitdir}
}