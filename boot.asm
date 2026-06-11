; boot.asm — BIOS bootloader that loads a kernel from disk
; assemble: nasm -f bin boot.asm -o boot.bin

BITS 16
ORG 0x7C00

start:
    ; set up stack
    xor ax, ax
    mov ss, ax
    mov sp, 0x7C00

    ; print message
    mov si, msg_loading
    call print_string

    ; ---------------------------
    ; load kernel: 16 sectors from LBA 1 into 0x1000
    ; ---------------------------

    mov bx, 0x1000        ; ES:BX = load address (we'll set ES=0)
    xor ax, ax
    mov es, ax


    mov ah, 0x02          ; BIOS: read sectors
    mov al, 16            ; number of sectors
    mov ch, 0x00          ; cylinder 0
    mov cl, 0x02          ; sector 2 (CHS sectors start at 1; sector 1 is boot)
    mov dh, 0x00          ; head 0
    mov dl, 0x00          ; drive 0 (floppy) or BIOS sets this for HDD; often 0x80

    int 0x13
    jc disk_error         ; if carry set, error

    ; print success
    mov si, msg_done
    call print_string

    ; jump to kernel at 0x1000
    jmp 0x0000:0x1000

disk_error:
    mov si, msg_error
    call print_string
hang:
    jmp hang

; ---------------------------
; print_string: SI -> 0-terminated string
; ---------------------------
print_string:
    pusha
.print_loop:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0x00
    mov bl, 0x07
    int 0x10
    jmp .print_loop
.done:
    popa
    ret

msg_loading: db "Loading kernel...", 0
msg_done:    db "Kernel loaded, jumping.", 0
msg_error:   db "Disk read error!", 0

; pad to 510 bytes
times 510 - ($ - $$) db 0

; boot signature
dw 0xAA55