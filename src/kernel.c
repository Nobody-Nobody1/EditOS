#include <stdint.h>
#include "screen.h"
#include "terminal.h"

__attribute__((section(".text.kernel_main")))
void kernel_main(void) {
    // Always clear and initialize the screen first
    screen_print("Kernel reached kernel_main!\n", 0x0F);
    screen_clear(0x0F);
    screen_print("EditOS kernel loaded!\n", 0x0F);

    // Start the terminal
    terminal_init();
    terminal_run();

    // Fallback idle loop (should never be reached)
    while (1) {
        __asm__ __volatile__("hlt");
    }
}