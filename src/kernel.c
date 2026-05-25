#include <stdint.h>
#include "screen.h"

__attribute__((section(".text.kernel_main")))
void kernel_main(void) {
    screen_clear(0x0F);
    screen_print("EditOS kernel loaded!\n", 0x0F);

    while (1) {
        // Eventually: handle interrupts, tasks, etc.
        __asm__ __volatile__("hlt");
    }
}