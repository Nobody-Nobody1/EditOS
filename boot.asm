org 0x7c00
bits 16

start:
    mov ah, 0x0e
    mov al, 'H'
    int 0x10
    mov ah, 0x0e
    mov al, 'I'
    int 0x10
    mov ah, 0x0e
    mov al, '!'
    int 0x10

wait_for_key:
    mov ah,  0x00
    int 0x16
    mov ah, 0x0e
    mov bh, 0x00
    mov bl, 0x07
    int 0x10
    jmp wait_for_key

hang:
    jmp $

times 510-($-$$) db 0
dw 0xaa55