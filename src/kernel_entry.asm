; nasm: -f elf32
BITS 32
GLOBAL kernel_entry
EXTERN kernel_main

kernel_entry:
    call kernel_main

.hang:
    hlt
    jmp .hang