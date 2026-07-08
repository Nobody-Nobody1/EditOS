// FOLDER=userspace/bin/framebuffer
#include "framebufferlib.h"
#include <stdio.h>
#include <unistd.h>

int main() {
    framebuffer_t fb;

    if (fb_init(&fb) < 0) {
        printf("Framebuffer initialization failed.\n");
        return 1;
    }

    for (int i = 0; i < 16; i++) {

        uint32_t color;

        if (fb.bpp == 8) {
            // In 8-bit mode, color is a palette index
            color = (uint8_t)i;
        } else {
            // In truecolor modes, generate a visible gradient
            uint8_t r = (i * 16) & 0xFF;
            uint8_t g = (255 - i * 16) & 0xFF;
            uint8_t b = (i * 32) & 0xFF;
            color = (0xFF << 24) | (r << 16) | (g << 8) | b;
        }

        fb_fill(&fb, color);
        sleep(1);
    }

    while (1) {
        sleep(1);
    }

    fb_close(&fb);
    return 0;
}