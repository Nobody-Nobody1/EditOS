BITS 16
ORG 0x1000

start:
    mov si, msg
.print:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp .print

.done:
    cli
    hlt
    jmp $
    
msg: db "Kernel is running!", 0