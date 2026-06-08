; ============================
; EditOS Stage2 (FAT32 loader)
; ============================

BITS 16
ORG 0x9000

%include "kernel_info.inc"     ; defines KERNEL_START_CLUSTER

%define KERNEL_LOAD_SEG 0x1000
%define KERNEL_LOAD_OFF 0x0000

%define FATBUF_SEG 0x2000
%define FATBUF_OFF 0x0000

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax

    mov si, msg_stage2
    call puts
    call newline

    mov [boot_drive], dl

; ----------------------------
; Read FAT32 boot sector (LBA 0)
; ----------------------------
    mov ax, 0x0600
    mov es, ax
    xor bx, bx

    mov byte [dap_size], 16
    mov byte [dap_reserved], 0
    mov word [dap_num], 1
    mov word [dap_buf], bx
    mov word [dap_bufseg], es
    mov dword [dap_lba], 0
    mov dword [dap_lba+4], 0

    mov si, dap
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

; ----------------------------
; Parse BPB (boot sector in ES=0x0600, vars in DS=0)
; ----------------------------
    xor ax, ax
    mov ds, ax

    mov ax, es:[11]
    mov [bps], ax

    mov al, es:[13]
    mov [spc], al

    mov ax, es:[14]
    mov [reserved], ax

    mov al, es:[16]
    mov [numfats], al

    mov eax, es:[36]
    mov [fatsz], eax

    mov si, msg_bpb_ok
    call puts
    call newline

; Compute FAT start LBA
    movzx eax, word [reserved]
    mov [fat_lba], eax

; Compute data region LBA
    movzx ecx, byte [numfats]
    mov eax, [fatsz]
    mul ecx
    add eax, [fat_lba]
    mov [data_lba], eax

; ----------------------------
; Load FAT into memory
; ----------------------------
    mov ax, FATBUF_SEG
    mov es, ax
    xor bx, bx

    mov byte [dap_size], 16
    mov byte [dap_reserved], 0
    mov ax, [fatsz]          ; low 16 bits are enough for this image
    mov [dap_num], ax
    mov word [dap_buf], bx
    mov word [dap_bufseg], es
    mov eax, [fat_lba]
    mov [dap_lba], eax
    mov dword [dap_lba+4], 0

    mov si, dap
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

    mov si, msg_fat_ok
    call puts
    call newline

; ----------------------------
; Load kernel by cluster chain
; ----------------------------
    ; ES:BX = kernel load address
    mov ax, KERNEL_LOAD_SEG
    mov es, ax
    mov bx, KERNEL_LOAD_OFF

    mov ecx, KERNEL_START_CLUSTER

load_cluster:
    ; compute LBA of this cluster
    push ecx
    call cluster_to_lba
    pop ecx

    mov byte [dap_size], 16
    mov byte [dap_reserved], 0
    movzx ax, byte [spc]
    mov [dap_num], ax
    mov [dap_buf], bx
    mov ax, es
    mov [dap_bufseg], ax
    mov [dap_lba], eax
    mov dword [dap_lba+4], 0

    mov si, dap
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

    ; advance ES:BX by cluster size
    mov ax, [bps]
    movzx dx, byte [spc]
    mul dx                   ; AX = bps * spc
    add bx, ax
    jnc .no_carry
    mov ax, es
    inc ax
    mov es, ax
.no_carry:

    ; read next cluster from FAT
    push ds
    mov ax, FATBUF_SEG
    mov ds, ax

    mov edx, ecx
    shl edx, 2
    mov eax, [ds:edx]

    pop ds

    cmp eax, 0x0FFFFFF8
    jae kernel_done

    mov ecx, eax
    jmp load_cluster

kernel_done:
    mov si, msg_kernel_ok
    call puts
    call newline

; ----------------------------
; Enter protected mode
; ----------------------------
    cli
    lgdt [gdt_desc]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:pm_entry

; ============================
; 32-bit mode
; ============================
BITS 32
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax

    mov esp, 0x200000

    jmp 0x00010000

; ============================
; Back to 16-bit data
; ============================
BITS 16

cluster_to_lba:
    push edx
    mov eax, ecx
    sub eax, 2
    movzx edx, byte [spc]
    mul edx
    add eax, [data_lba]
    pop edx
    ret

puts:
    mov ah, 0x0E
.next:
    lodsb
    or al, al
    jz .done
    int 0x10
    jmp .next
.done:
    ret

newline:
    mov ah, 0x0E
    mov al, 0x0D
    int 0x10
    mov al, 0x0A
    int 0x10
    ret

msg_stage2     db "[BOOT] Stage2 started",0
msg_bpb_ok     db "[BOOT] BPB OK",0
msg_fat_ok     db "[BOOT] FAT loaded",0
msg_kernel_ok  db "[BOOT] Kernel loaded",0
msg_disk       db "[BOOT] Disk error!",0

boot_drive db 0

bps        dw 0
spc        db 0
reserved   dw 0
numfats    db 0
fatsz      dd 0
fat_lba    dd 0
data_lba   dd 0

dap:
dap_size     db 16
dap_reserved db 0
dap_num      dw 0
dap_buf      dw 0
dap_bufseg   dw 0
dap_lba      dd 0
             dd 0

gdt_start:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_end:

gdt_desc:
    dw gdt_end - gdt_start - 1
    dd gdt_start

disk_error:
    mov si, msg_disk
    call puts
    call newline
    hlt
    jmp disk_error