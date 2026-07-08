#ifndef FRAMEBUFFERLIB_H
#define FRAMEBUFFERLIB_H

#include <stdint.h>
#include <linux/fb.h>

typedef struct {
    int fb_fd;
    struct fb_fix_screeninfo fix;
    struct fb_var_screeninfo var;

    int width;
    int height;
    int bpp;        // bits per pixel
    int pitch;      // bytes per scanline

    long fb_size;
    uint8_t *fb_addr;
} framebuffer_t;

int fb_init(framebuffer_t *fb);
void fb_close(framebuffer_t *fb);

void fb_putpixel(framebuffer_t *fb, int x, int y, uint32_t color);
void fb_fill(framebuffer_t *fb, uint32_t color);
void fb_rect(framebuffer_t *fb, int x, int y, int w, int h, uint32_t color);

#endif