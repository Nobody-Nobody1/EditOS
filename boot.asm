org 0x7c00
bits 16

mov cx, 0

wait_for_key:
    mov ah,  0x00
    int 0x16

    cmp al, 13
    je handle_enter

    cmp al, 8
    je handle_backspace

    mov ah, 0x0e
    mov bh, 0x00
    mov bl, 0x07
    int 0x10

    inc cx
    jmp wait_for_key

handle_enter:
    mov ah, 0x0e
    mov al, 13
    int 0x10
    mov al, 10
    int 0x10
    mov cx, 0
    jmp wait_for_key

handle_backspace:
    cmp cx, 0
    je wait_for_key

    mov ah, 0x0e
    mov al, 8
    int 0x10
    mov al, ' '
    int 0x10
    mov al, 8
    int 0x10

    dec cx
    jmp wait_for_key

hang:
    jmp $

times 510-($-$$) db 0
dw 0xaa55