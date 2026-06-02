#include <console.h>

void kernel_main(void) {
    console_init();
    console_clear();

    console_write_color("EditOS Kernel Loaded\n",
        CONSOLE_COLOR_LIGHT_GREEN, CONSOLE_COLOR_BLACK);
    console_write("----------------------------------------\n");

    console_write("Console initialized successfully.\n");
    console_write("Bootloader -> Stage2 -> Protected Mode -> Kernel\n");
    console_write("Everything is working smoothly.\n\n");

    console_write_color("Welcome, User!\n",
        CONSOLE_COLOR_CYAN, CONSOLE_COLOR_BLACK);

    console_write_color("Red text\n",
        CONSOLE_COLOR_LIGHT_RED, CONSOLE_COLOR_BLACK);
    console_write_color("Blue text\n",
        CONSOLE_COLOR_LIGHT_BLUE, CONSOLE_COLOR_BLACK);
    console_write_color("White text\n",
        CONSOLE_COLOR_WHITE, CONSOLE_COLOR_BLACK);

    for (;;) {
        __asm__ __volatile__("hlt");
    }
}