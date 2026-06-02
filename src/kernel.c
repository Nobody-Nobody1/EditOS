// Simple 32-bit freestanding kernel
void kmain(void) {
    char *vga = (char *)0xB8000;

    vga[0] = 'O';
    vga[1] = 0x0F;
    vga[2] = 'K';
    vga[3] = 0x0F;

    for (;;)
        ;
}