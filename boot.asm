; boot.asm - EditOS bootloader (16-bit real mode)

BITS 16
ORG 0x7C00

start:
    ; Set up segment registers
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; Print message
    mov si, msg
.print_char:
    lodsb               ; AL = [SI], SI++
    or  al, al
    jz  .done_print
    mov ah, 0x0E        ; BIOS teletype
    mov bh, 0x00        ; page
    mov bl, 0x07        ; attribute (light gray)
    int 0x10
    jmp .print_char

.done_print:
.hang:
    hlt
    jmp .hang

msg: db "EditOS bootloader running...", 0x0D, 0x0A, 0

; Pad to 510 bytes, then add boot signature 0xAA55
times 510 - ($ - $$) db 0
dw 0xAA55