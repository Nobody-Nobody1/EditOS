ENTRY(kernel_main)

SECTIONS
{
    /* Kernel load address: must match bootloader (0x00010000) */
    . = 0x00010000;

    /* Code section */
    .text : ALIGN(4) {
        *(.text*)
    }

    /* Read‑only data (strings, constants) */
    .rodata : ALIGN(4) {
        *(.rodata*)
    }

    /* Initialized data */
    .data : ALIGN(4) {
        *(.data*)
    }

    /* Uninitialized data (zero‑filled) */
    .bss : ALIGN(4) {
        *(.bss*)
        *(COMMON)
    }
}