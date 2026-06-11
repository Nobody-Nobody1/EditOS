; kernel.asm — assembled as flat binary, loaded at 0x1000

BITS 16
ORG 0x1000

start_kernel:
    mov si, msg_kernel
    mov ah, 0x0E
.print_loop:
    lodsb
    or al, al
    jz .done
    int 0x10
    jmp .print_loop
.done:
    jmp $

msg_kernel: db "Kernel is running!", 0