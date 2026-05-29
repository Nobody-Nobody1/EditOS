; EditOS bootloader (corrected load address + FS header LBA export)
; Loads kernel at 0x00010000 and jumps to it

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

    ; -------------------------
    ; Clear VGA text buffer
    ; -------------------------
    mov ax, 0xB800
    mov es, ax
    xor di, di
    mov ax, 0x0720          ; ' ' with light grey on black
    mov cx, 80*25
    rep stosw

    ; Restore ES back to 0 for normal use
    xor ax, ax
    mov es, ax

    ; Save BIOS boot drive
    mov [boot_drive], dl

    mov si, msg_boot
    call print_string

    ; Load kernel at physical 0x00010000
    ; ES = 0x1000 → 0x1000 * 16 = 0x00010000
    mov ax, 0x1000
    mov es, ax
    xor bx, bx

    mov si, msg_load
    call print_string

    mov dl, [boot_drive]
    mov ah, 0x02        ; BIOS read sectors
    mov al, [kernel_sectors]
    mov ch, 0
    mov dh, 0
    mov cl, 2           ; sector 2 = first kernel sector
    int 0x13
    jc disk_error

    mov si, msg_ok
    call print_string

    ; ------------------------------------
    ; Compute FS_HEADER_LBA = 1 + kernel_sectors
    ; and store it at physical 0x00009000
    ; ------------------------------------
    xor eax, eax
    mov al, [kernel_sectors]   ; AL = kernel_sectors
    add eax, 1                 ; FS_HEADER_LBA = 1 + kernel_sectors
    mov dword [0x9000], eax    ; store for kernel (phys 0x00009000)

    ; Enable A20
    call enable_a20

    ; Load GDT
    lgdt [gdt_descriptor]

    ; Enter protected mode
    cli
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp CODE_SEG:init_pm

; ---------------- 32-bit mode ----------------

BITS 32

init_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov esp, 0x90000

    ; Jump to kernel at 0x00010000
    mov eax, 0x00010000
    jmp eax

hang:
    hlt
    jmp hang

; ---------------- Helpers ----------------

BITS 16

print_string:
    pusha
.print_loop:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0
    mov bl, 0x07
    int 0x10
    jmp .print_loop
.done:
    popa
    ret

disk_error:
    mov si, msg_disk_err
    call print_string
    jmp $

enable_a20:
    mov ax, 0x2401
    int 0x15
    ret

; ---------------- GDT ----------------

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

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ---------------- Data ----------------

msg_boot     db "EditOS bootloader running...", 0x0D, 0x0A, 0
msg_load     db "Loading kernel...", 0x0D, 0x0A, 0
msg_ok       db "Kernel loaded.", 0x0D, 0x0A, 0
msg_disk_err db "Disk read error!", 0

global kernel_sectors
kernel_sectors db 0   ; patched by build_disk.py

boot_drive db 0

times 510-($-$$) db 0
dw 0xAA55