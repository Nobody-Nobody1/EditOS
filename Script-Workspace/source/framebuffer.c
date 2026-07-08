// FOLDER=userspace/bin/framebuffer
#include "framebufferlib.h"
#include <stdio.h>
#include <unistd.h>

static uint32_t make_color(int bpp, uint8_t r, uint8_t g, uint8_t b) {
    if (bpp == 24) {
        return (r << 16) | (g << 8) | b;   // RGB888
    } else {
        return (0xFF << 24) | (r << 16) | (g << 8) | b; // ARGB8888
    }
}

int main() {
    framebuffer_t fb;

    if (fb_init(&fb) < 0) {
        printf("Framebuffer initialization failed.\n");
        return 1;
    }

    printf("RGB Grid with Borders\n");
    printf("Resolution: %dx%d\n", fb.width, fb.height);
    printf("BPP: %d\n", fb.bpp);
    printf("Pitch: %d\n", fb.pitch);

    // Size of each color block
    int block_w = 8;
    int block_h = 8;

    // Number of blocks horizontally and vertically
    int blocks_x = fb.width / block_w;
    int blocks_y = fb.height / block_h;

    // Fixed blue so you can see red/green clearly
    uint8_t blue = 128;

    uint32_t black = make_color(fb.bpp, 0, 0, 0);

    for (int by = 0; by < blocks_y; by++) {
        uint8_t g = (by * 256) / blocks_y;

        for (int bx = 0; bx < blocks_x; bx++) {
            uint8_t r = (bx * 256) / blocks_x;

            uint32_t color = make_color(fb.bpp, r, g, blue);

            int x0 = bx * block_w;
            int y0 = by * block_h;

            // Draw block interior
            for (int y = y0 + 1; y < y0 + block_h - 1; y++) {
                for (int x = x0 + 1; x < x0 + block_w - 1; x++) {
                    fb_putpixel(&fb, x, y, color);
                }
            }

            // Draw black border
            for (int x = x0; x < x0 + block_w; x++) {
                fb_putpixel(&fb, x, y0, black);
                fb_putpixel(&fb, x, y0 + block_h - 1, black);
            }
            for (int y = y0; y < y0 + block_h; y++) {
                fb_putpixel(&fb, x0, y, black);
                fb_putpixel(&fb, x0 + block_w - 1, y, black);
            }
        }
    }

    while (1) sleep(1);
}