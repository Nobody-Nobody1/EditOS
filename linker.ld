ENTRY(kernel_main)

SECTIONS
{
    . = 0x00010000;

    /* Put kernel_main first at the start of .text */
    .text : ALIGN(4) {
        *(.text.kernel_main)
        *(.text*)
    }

    .rodata : ALIGN(4) {
        *(.rodata*)
    }

    .data : ALIGN(4) {
        *(.data*)
    }

    .bss : ALIGN(4) {
        *(.bss*)
        *(COMMON)
    }
}