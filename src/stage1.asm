BITS 16
ORG 0x7C00

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [boot_drive], dl

    ; Load stage2 (starting at LBA 1) to 0000:8000
    mov ax, 0x0000
    mov es, ax
    mov bx, 0x8000

    mov dl, [boot_drive]
    mov ah, 0x02            ; INT 13h read
    mov al, STAGE2_SECTORS  ; number of sectors
    mov ch, 0               ; cylinder 0
    mov dh, 0               ; head 0
    mov cl, 2               ; sector 2 (1 = boot, 2 = stage2 start)
    int 0x13
    jc disk_error

    jmp 0x0000:0x8000       ; jump to stage2

disk_error:
    jmp disk_error

boot_drive db 0
STAGE2_SECTORS equ 4        ; adjust if stage2 grows

times 510-($-$$) db 0
dw 0xAA55