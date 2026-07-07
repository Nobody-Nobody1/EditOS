// FOLDER=userspace/bin/framebuffer
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <drm/drm.h>
#include <drm/drm_mode.h>

static void die(const char *msg) {
    perror(msg);
    _exit(1);
}

int main(void) {
    int fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (fd < 0)
        die("open /dev/dri/card0");

    /* -------------------------------
       GETRESOURCES (counts)
       ------------------------------- */
    struct drm_mode_card_res res = {0};
    if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0)
        die("GETRESOURCES (counts)");

    if (res.count_connectors == 0 || res.count_crtcs == 0)
        die("No connectors or CRTCs");

    /* Allocate ALL arrays the kernel may write into */
    uint32_t *fbs        = res.count_fbs        ? malloc(sizeof(uint32_t) * res.count_fbs)        : NULL;
    uint32_t *crtcs      = res.count_crtcs      ? malloc(sizeof(uint32_t) * res.count_crtcs)      : NULL;
    uint32_t *connectors = res.count_connectors ? malloc(sizeof(uint32_t) * res.count_connectors) : NULL;
    uint32_t *encoders   = res.count_encoders   ? malloc(sizeof(uint32_t) * res.count_encoders)   : NULL;

    if ((res.count_fbs && !fbs) ||
        (res.count_crtcs && !crtcs) ||
        (res.count_connectors && !connectors) ||
        (res.count_encoders && !encoders))
        die("malloc GETRESOURCES arrays");

    /* Set ALL pointers */
    res.fb_id_ptr        = (uintptr_t)fbs;
    res.crtc_id_ptr      = (uintptr_t)crtcs;
    res.connector_id_ptr = (uintptr_t)connectors;
    res.encoder_id_ptr   = (uintptr_t)encoders;

    /* -------------------------------
       GETRESOURCES (ids)
       ------------------------------- */
    if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0)
        die("GETRESOURCES (ids)");

    uint32_t conn_id = connectors[0];
    uint32_t crtc_id = crtcs[0];

    /* -------------------------------
       GETCONNECTOR (counts)
       ------------------------------- */
    struct drm_mode_get_connector conn = {
        .connector_id = conn_id,
    };
    if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0)
        die("GETCONNECTOR (counts)");

    if (conn.count_modes == 0)
        die("No modes on connector");

    /* Allocate ALL connector arrays */
    uint32_t *enc_ids   = conn.count_encoders ? malloc(sizeof(uint32_t) * conn.count_encoders) : NULL;
    uint32_t *prop_ids  = conn.count_props    ? malloc(sizeof(uint32_t) * conn.count_props)    : NULL;
    uint64_t *prop_vals = conn.count_props    ? malloc(sizeof(uint64_t) * conn.count_props)    : NULL;
    struct drm_mode_modeinfo *modes =
        malloc(sizeof(struct drm_mode_modeinfo) * conn.count_modes);

    if ((conn.count_encoders && !enc_ids) ||
        (conn.count_props && (!prop_ids || !prop_vals)) ||
        !modes)
        die("malloc connector arrays");

    /* Set ALL connector pointers */
    conn.encoders_ptr    = (uintptr_t)enc_ids;
    conn.props_ptr       = (uintptr_t)prop_ids;
    conn.prop_values_ptr = (uintptr_t)prop_vals;
    conn.modes_ptr       = (uintptr_t)modes;

    /* -------------------------------
       GETCONNECTOR (modes + props)
       ------------------------------- */
    if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0)
        die("GETCONNECTOR (modes)");

    /* Copy first mode */
    struct drm_mode_modeinfo mode;
    memcpy(&mode, &modes[0], sizeof(mode));

    /* -------------------------------
       CREATE_DUMB
       ------------------------------- */
    struct drm_mode_create_dumb create = {
        .width  = mode.hdisplay,
        .height = mode.vdisplay,
        .bpp    = 32,
    };
    if (ioctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &create) < 0)
        die("CREATE_DUMB");

    uint32_t handle = create.handle;
    uint32_t pitch  = create.pitch;
    uint32_t size   = create.size;

    /* -------------------------------
       ADDFB
       ------------------------------- */
    struct drm_mode_fb_cmd fb = {
        .width  = mode.hdisplay,
        .height = mode.vdisplay,
        .pitch  = pitch,
        .bpp    = 32,
        .depth  = 24,
        .handle = handle,
    };
    if (ioctl(fd, DRM_IOCTL_MODE_ADDFB, &fb) < 0)
        die("ADDFB");

    /* -------------------------------
       MAP_DUMB
       ------------------------------- */
    struct drm_mode_map_dumb map = { .handle = handle };
    if (ioctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &map) < 0)
        die("MAP_DUMB");

    uint8_t *fbmem = mmap(NULL, size, PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, map.offset);
    if (fbmem == MAP_FAILED)
        die("mmap");

    /* -------------------------------
       Fill screen with a color
       ------------------------------- */
    uint32_t color = 0x003060A0;
    for (uint32_t y = 0; y < mode.vdisplay; y++) {
        uint8_t *row = fbmem + y * pitch;
        for (uint32_t x = 0; x < mode.hdisplay; x++) {
            *(uint32_t *)(row + x * 4) = color;
        }
    }

    /* -------------------------------
       SETCRTC
       ------------------------------- */
    struct drm_mode_crtc crtc = {
        .crtc_id            = crtc_id,
        .fb_id              = fb.fb_id,
        .set_connectors_ptr = (uintptr_t)&conn_id,
        .count_connectors   = 1,
        .mode               = mode,
        .mode_valid         = 1,
    };
    if (ioctl(fd, DRM_IOCTL_MODE_SETCRTC, &crtc) < 0)
        die("SETCRTC");

    /* GUI-only: never exit */
    for (;;)
        pause();

    return 0;
}