// FOLDER=userspace/bin/framebuffer
#include "framebufferlib.h"
#include <stdio.h>
#include <unistd.h>

static uint32_t make_color(int bpp, uint8_t r, uint8_t g, uint8_t b) {
    if (bpp == 24) {
        // 24-bit framebuffer expects RGB (no alpha)
        return (r << 16) | (g << 8) | b;
    } else {
        // 32-bit framebuffer expects ARGB
        return (0xFF << 24) | (r << 16) | (g << 8) | b;
    }
}

int main() {
    framebuffer_t fb;

    if (fb_init(&fb) < 0) {
        printf("Framebuffer initialization failed.\n");
        return 1;
    }

    printf("Framebuffer Test\n");
    printf("Resolution: %dx%d\n", fb.width, fb.height);
    printf("BPP: %d\n", fb.bpp);
    printf("Pitch: %d\n", fb.pitch);

    // Test colors (RGB)
    uint8_t test_colors[][3] = {
        {255,   0,   0}, // Red
        {  0, 255,   0}, // Green
        {  0,   0, 255}, // Blue
        {255, 255,   0}, // Yellow
        {255,   0, 255}, // Magenta
        {  0, 255, 255}, // Cyan
        {255, 255, 255}, // White
        {  0,   0,   0}  // Black
    };

    int num_colors = sizeof(test_colors) / sizeof(test_colors[0]);

    for (int i = 0; i < num_colors; i++) {
        uint8_t r = test_colors[i][0];
        uint8_t g = test_colors[i][1];
        uint8_t b = test_colors[i][2];

        uint32_t color = make_color(fb.bpp, r, g, b);

        fb_fill(&fb, color);
        sleep(1);
    }

    while (1) {
        sleep(1);
    }

    fb_close(&fb);
    return 0;
}