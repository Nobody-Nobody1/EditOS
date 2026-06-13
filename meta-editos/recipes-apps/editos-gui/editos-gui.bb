SUMMARY = "EditOS GUI"
LICENSE = "MIT"
SRC_URI = "file://editos-gui.py \
           file://editos-gui.service \
"

S = "${WORKDIR}"

inherit systemd

SYSTEMD_SERVICE:${PN} = "editos-gui.service"

do_install() {
    install -d ${D}/usr/bin
    install -m 0755 editos-gui.py ${D}/usr/bin/editos-gui

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/editos-gui.service ${D}${systemd_system_unitdir}
}