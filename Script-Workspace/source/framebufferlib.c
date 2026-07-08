#include "framebufferlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <string.h>

int fb_init(framebuffer_t *fb) {
    fb->fb_fd = open("/dev/fb0", O_RDWR);
    if (fb->fb_fd < 0) {
        perror("open /dev/fb0");
        return -1;
    }

    ioctl(fb->fb_fd, FBIOGET_FSCREENINFO, &fb->fix);
    ioctl(fb->fb_fd, FBIOGET_VSCREENINFO, &fb->var);

    fb->width  = fb->var.xres;
    fb->height = fb->var.yres;
    fb->bpp    = fb->var.bits_per_pixel;

    // Try sysfs stride first
    FILE *f = fopen("/sys/class/graphics/fb0/stride", "r");
    if (f) {
        fscanf(f, "%d", &fb->pitch);
        fclose(f);
    }

    // Fallback if sysfs not available
    if (fb->pitch <= 0)
        fb->pitch = fb->fix.line_length;

    // Final fallback
    if (fb->pitch <= 0)
        fb->pitch = fb->width * (fb->bpp / 8);

    fb->fb_size = fb->pitch * fb->height;

    fb->fb_addr = mmap(NULL, fb->fb_size,
                       PROT_READ | PROT_WRITE,
                       MAP_SHARED,
                       fb->fb_fd, 0);

    printf("Framebuffer initialized:\n");
    printf("  Resolution: %dx%d\n", fb->width, fb->height);
    printf("  BPP: %d\n", fb->bpp);
    printf("  Pitch: %d bytes\n", fb->pitch);
    printf("  FB Size: %ld bytes\n", fb->fb_size);

    return 0;
}

void fb_close(framebuffer_t *fb) {
    if (fb->fb_addr)
        munmap(fb->fb_addr, fb->fb_size);
    if (fb->fb_fd >= 0)
        close(fb->fb_fd);
}

void fb_putpixel(framebuffer_t *fb, int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= fb->width || y >= fb->height)
        return;

    uint8_t *addr = fb->fb_addr + y * fb->pitch + x * (fb->bpp / 8);

    switch (fb->bpp) {
        case 32: {
            uint32_t *p = (uint32_t *)addr;
            *p = color;
            break;
        }
        case 24: {
            addr[0] = (color >> 0) & 0xFF;   // B
            addr[1] = (color >> 8) & 0xFF;   // G
            addr[2] = (color >> 16) & 0xFF;  // R
            break;
        }
        case 16: { // RGB565
            uint16_t r = (color >> 19) & 0x1F;
            uint16_t g = (color >> 10) & 0x3F;
            uint16_t b = (color >> 3)  & 0x1F;
            uint16_t rgb565 = (r << 11) | (g << 5) | b;
            *(uint16_t *)addr = rgb565;
            break;
        }
        case 8: {
            *addr = (uint8_t)color;
            break;
        }
        default:
            break;
    }
}

void fb_fill(framebuffer_t *fb, uint32_t color) {
    for (int y = 0; y < fb->height; y++) {
        uint8_t *row = fb->fb_addr + y * fb->pitch;

        switch (fb->bpp) {
            case 32: {
                uint32_t *p = (uint32_t *)row;
                for (int x = 0; x < fb->width; x++) {
                    p[x] = color;
                }
                break;
            }
            case 24: {
                for (int x = 0; x < fb->width; x++) {
                    uint8_t *px = row + x * 3;
                    px[0] = (color >> 0) & 0xFF;
                    px[1] = (color >> 8) & 0xFF;
                    px[2] = (color >> 16) & 0xFF;
                }
                break;
            }
            case 16: {
                uint16_t r = (color >> 19) & 0x1F;
                uint16_t g = (color >> 10) & 0x3F;
                uint16_t b = (color >> 3)  & 0x1F;
                uint16_t rgb565 = (r << 11) | (g << 5) | b;
                uint16_t *p = (uint16_t *)row;
                for (int x = 0; x < fb->width; x++) {
                    p[x] = rgb565;
                }
                break;
            }
            case 8: {
                memset(row, (uint8_t)color, fb->pitch);
                break;
            }
            default:
                break;
        }
    }
}

void fb_rect(framebuffer_t *fb, int x, int y, int w, int h, uint32_t color) {
    for (int yy = y; yy < y + h; yy++) {
        if (yy < 0 || yy >= fb->height) continue;

        for (int xx = x; xx < x + w; xx++) {
            if (xx < 0 || xx >= fb->width) continue;
            fb_putpixel(fb, xx, yy, color);
        }
    }
}