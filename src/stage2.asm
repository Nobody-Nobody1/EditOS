BITS 16
ORG 0x8000

start_stage2:
    ; Prove we’re in stage2
    mov al, 'S'
    mov ah, 0x0E
    int 0x10

    ; VGA 13h
    mov ax, 0x0013
    int 0x10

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

; -------- 32-bit code --------
BITS 32
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov esp, 0x90000

    ; Flat write to VGA memory at 0xA0000
    mov edi, 0xA0000
    mov ecx, 320*200
    mov al, 0x04          ; red-ish
    rep stosb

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