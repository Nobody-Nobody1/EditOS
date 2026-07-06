// FOLDER=userspace/bin/framebuffer
// EditOS Framebuffer Engine (basic version)

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <sys/ioctl.h>

static int fb_fd = -1;
static uint8_t *fb_ptr = NULL;
static long fb_screensize = 0;

static struct fb_var_screeninfo vinfo;
static struct fb_fix_screeninfo finfo;

int fb_init() {
    fb_fd = open("/dev/fb0", O_RDWR);
    if (fb_fd < 0) {
        perror("open /dev/fb0");
        return -1;
    }

    if (ioctl(fb_fd, FBIOGET_FSCREENINFO, &finfo)) {
        perror("FBIOGET_FSCREENINFO");
        return -1;
    }

    if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &vinfo)) {
        perror("FBIOGET_VSCREENINFO");
        return -1;
    }

    fb_screensize = vinfo.yres * finfo.line_length;

    fb_ptr = mmap(0, fb_screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
    if ((intptr_t)fb_ptr == -1) {
        perror("mmap framebuffer");
        return -1;
    }

    return 0;
}

void fb_putpixel(int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= vinfo.xres || y >= vinfo.yres) return;

    long location = (x * (vinfo.bits_per_pixel / 8)) + (y * finfo.line_length);

    if (vinfo.bits_per_pixel == 32) {
        *((uint32_t*)(fb_ptr + location)) = color;
    }
}

void fb_fill(uint32_t color) {
    for (int y = 0; y < vinfo.yres; y++) {
        for (int x = 0; x < vinfo.xres; x++) {
            fb_putpixel(x, y, color);
        }
    }
}

void fb_draw_rect(int x, int y, int w, int h, uint32_t color) {
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            fb_putpixel(xx, yy, color);
        }
    }
}

void fb_close() {
    if (fb_ptr) munmap(fb_ptr, fb_screensize);
    if (fb_fd >= 0) close(fb_fd);
}

int main() {
    if (fb_init() < 0) {
        printf("Framebuffer init failed.\n");
        return 1;
    }

    // Test: fill screen with dark gray
    fb_fill(0x222222);

    // Test: draw a blue rectangle
    fb_draw_rect(50, 50, 200, 100, 0x0033CC);

    fb_close();
    return 0;
}