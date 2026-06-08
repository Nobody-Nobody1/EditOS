; EditOS FAT32 Boot Sector (Stage 1)
; nasm -f bin boot.asm -o boot.bin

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

    ; -------------------------
    ; Print Stage1 messages
    ; -------------------------
    mov si, msg_stage1_start
    mov bl, 0x0A
    call log
    call newline

    mov si, msg_stage1_done
    mov bl, 0x0A
    call log
    call newline

        ; -------------------------
    ; Load Stage2 (LBA 2 → 0x0000:0x9000)
    ; -------------------------
    mov ax, 0
    mov es, ax
    mov bx, 0x9000          ; load address matches ORG 0x9000

    mov byte [dap_size], 16
    mov byte [dap_reserved], 0
    mov word [dap_num_sectors], 4    ; adjust if Stage2 > 4 sectors
    mov word [dap_buffer], bx
    mov word [dap_buffer_seg], es
    mov dword [dap_lba_low], 2
    mov dword [dap_lba_high], 0

    mov si, dap
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

    ; jump to Stage2
    jmp 0x0000:0x9000

; -------------------------
; LOG FUNCTIONS (must be before padding)
; -------------------------
log:
    mov ah, 0x0E
.log_loop:
    lodsb
    or al, al
    jz .done
    int 0x10
    jmp .log_loop
.done:
    ret

newline:
    mov ah, 0x0E
    mov al, 0x0D
    int 0x10
    mov al, 0x0A
    int 0x10
    ret

; -------------------------
; Strings
; -------------------------
msg_stage1_start db "[BOOT] Stage1 started",0
msg_stage1_done  db "[BOOT] Stage1 done",0

boot_drive db 0

; -------------------------
; DAP
; -------------------------
dap:
dap_size        db 16
dap_reserved    db 0
dap_num_sectors dw 0
dap_buffer      dw 0
dap_buffer_seg  dw 0
dap_lba_low     dd 0
dap_lba_high    dd 0

; -------------------------
; Disk error handler
; -------------------------
disk_error:
    mov si, msg_disk_error
    mov bl, 0x0C
    call log
    cli
    hlt
    jmp disk_error

msg_disk_error db "[BOOT] Disk read error!",0

; -------------------------
; Boot signature
; -------------------------
times 510 - ($ - $$) db 0
dw 0xAA55