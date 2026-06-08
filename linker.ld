ENTRY(kernel_entry)

SECTIONS
{
    . = 0x00010000;   /* physical address where Stage2 jumps */

    .text : {
        *(.text*)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        *(.bss*)
        *(COMMON)
    }
}