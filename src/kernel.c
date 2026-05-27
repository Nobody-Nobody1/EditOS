#include <stdint.h>

#include "screen.h"
#include "disk.h"
#include "filesystem.h"
#include "terminal.h"

__attribute__((section(".text.kernel_main")))
void kernel_main(void) {
    screen_clear(0x0F);
    screen_print("Kernel reached kernel_main!\n", 0x0F);
    screen_print("editOS kernel loaded!\n", 0x0F);

    screen_print("Initializing disk...\n", 0x0F);
    disk_init();
    screen_print("Disk initialized.\n", 0x0F);

    screen_print("Initializing filesystem...\n", 0x0F);
    filesystem_init();
    screen_print("Filesystem initialized.\n", 0x0F);

    screen_print("Starting terminal...\n", 0x0F);
    screen_clear(0x0F);
    terminal_init();
    terminal_run();

    // Never return
    while (1) {
        __asm__ __volatile__("hlt");
    }
}