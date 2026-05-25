#include <stdint.h>
#include "screen.h"
#include "terminal.h"

__attribute__((section(".text.kernel_main")))
void kernel_main(void) {
    // Clear the screen and show a boot message
    screen_clear(0x0F);
    screen_print("EditOS kernel loaded!\n", 0x0F);

    // Start the terminal
    terminal_init();
    terminal_run();

    // Fallback idle loop (should never reach here)
    while (1) {
        __asm__ __volatile__("hlt");
    }
}