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

    mov [boot_drive], dl      ; preserve boot drive

    ; --- Read header (sector 2) into 0x7E00 ---
    mov ah, 0x02              ; BIOS read sectors
    mov al, 1                 ; 1 sector (header)
    mov ch, 0                 ; cylinder 0
    mov dh, 0                 ; head 0
    mov cl, 2                 ; sector 2 (header)
    mov bx, 0x7E00
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; header layout:
    ; [0:2] = stage2_sectors (uint16)
    ; [2:4] = kernel_sectors (uint16)
    mov si, 0x7E00
    mov ax, [si]              ; stage2_sectors
    mov [stage2_sectors], ax

    ; --- Load stage2 starting at sector 3 into 0x0000:0x8000 ---
    xor ax, ax
    mov es, ax
    mov bx, 0x8000

    mov ah, 0x02
    mov al, byte [stage2_sectors] ; low byte is enough for floppy
    mov ch, 0
    mov dh, 0
    mov cl, 3                  ; stage2 starts at sector 3
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; --- Jump to stage2 at 0x0000:0x8000 ---
    jmp 0x0000:0x8000

disk_error:
    jmp disk_error

boot_drive      db 0
stage2_sectors  dw 0

times 510 - ($ - $$) db 0
dw 0xAA55