BITS 16
ORG 0x8000

STAGE2_LOAD_ADDR equ 0x8000

start_stage2:
    ; DL still has boot drive from BIOS
    mov [boot_drive], dl

    ; Optional: prove we're here
    mov al, 'S'
    mov ah, 0x0E
    int 0x10

    ; --- Read header (sector 2) into 0x9000 ---
    ; header layout:
    ;   [0:2] = stage2_sectors (uint16)
    ;   [2:4] = kernel_sectors (uint16)
    ;   [4:8] = kernel_entry   (uint32)
    mov ah, 0x02
    mov al, 1                 ; 1 sector (header)
    mov ch, 0
    mov dh, 0
    mov cl, 2                 ; sector 2
    mov bx, 0x9000
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov si, 0x9000
    mov ax, [si]              ; stage2_sectors
    mov [stage2_sectors], ax
    mov ax, [si+2]            ; kernel_sectors
    mov [kernel_sectors], ax
    mov eax, [si+4]           ; kernel_entry (32-bit)
    mov [kernel_entry], eax

    ; Text mode so kernel text is visible
    mov ax, 0x0003
    int 0x10

    ; ---- Load kernel to 0x00010000 (0x1000:0000) ----
    mov ax, 0x1000
    mov es, ax
    xor bx, bx

    ; compute starting sector for kernel: 3 + stage2_sectors
    mov ax, [stage2_sectors]
    mov cl, 3
    add cl, al                ; low byte is enough for floppy

    mov ah, 0x02              ; read sectors
    mov al, byte [kernel_sectors]
    mov ch, 0
    mov dh, 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Enable A20 (best effort)
    mov ax, 0x2401
    int 0x15

    ; Load GDT
    lgdt [gdt_descriptor]

    ; Enter protected mode
    cli
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pm_entry

disk_error:
    jmp disk_error

; -------- 32-bit code --------
BITS 32
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov esp, 0x90000

    ; Jump to kernel entry from header
    mov eax, [kernel_entry]
    jmp eax

.hang:
    jmp .hang

; -------- GDT --------
BITS 16

gdt_start:
gdt_null:   dq 0

gdt_code:   dw 0xFFFF, 0x0000
            db 0x00
            db 10011010b
            db 11001111b
            db 0x00

gdt_data:   dw 0xFFFF, 0x0000
            db 0x00
            db 10010010b
            db 11001111b
            db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

boot_drive       db 0
stage2_sectors   dw 0
kernel_sectors   dw 0
kernel_entry     dd 0