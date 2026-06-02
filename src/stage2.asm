BITS 16
ORG 0x8000

STAGE2_SECTORS  equ 4        ; must match disk layout
KERNEL_SECTORS  equ 8        ; adjust if kernel grows

start_stage2:
    ; Just to prove we’re here
    mov al, 'S'
    mov ah, 0x0E
    int 0x10

    ; Text mode so kernel text is visible
    mov ax, 0x0003
    int 0x10

    ; ---- Load kernel to 0x00010000 (0x1000:0000) ----
    mov ax, 0x1000
    mov es, ax
    xor bx, bx

    ; DL still holds boot drive from BIOS
    mov ah, 0x02              ; read sectors
    mov al, KERNEL_SECTORS    ; how many
    mov ch, 0                 ; cylinder 0
    mov dh, 0                 ; head 0
    mov cl, 2 + STAGE2_SECTORS ; sector after stage2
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

    ; Jump to kernel entry at 0x00010000
    mov eax, 0x00010000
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