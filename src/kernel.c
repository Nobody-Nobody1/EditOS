#include <stdint.h>
#include "screen.h"

__attribute__((section(".text.kernel_main")))
void kernel_main() {
    screen_clear(0x1F);   // blue background

    // *** no disk_init(), no filesystem_init() ***
    // disk_init();
    // filesystem_init();

    screen_draw_rect(20, 20, 100, 50, 0x0F);

    while (1) { }
}