[bits 16]

EXTERN stage2_entry

global stage2_jump_stage4

; Stage2 signature for stage1 to verify
dw 0x7A3B

entry_rm:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; Save boot drive from DL
    mov [boot_drive_save], dl

    ; Build minimal GDT at 0x8000
    mov di, 0x8000

    ; Null descriptor (selector 0x00)
    xor eax, eax
    stosd
    stosd

    ; Code segment descriptor (selector 0x08): base=0, limit=4GB, DPL=0, 32-bit, code
    mov eax, 0x0000FFFF
    stosd
    mov eax, 0x00CF9A00
    stosd

    ; Data segment descriptor (selector 0x10): base=0, limit=4GB, DPL=0, 32-bit, data RW
    mov eax, 0x0000FFFF
    stosd
    mov eax, 0x00CF9200
    stosd

    ; GDT pointer at 0x7E00
    mov word [0x7E00], 23     ; GDT byte limit - 1
    mov dword [0x7E02], 0x8000 ; GDT linear base
    lgdt [0x7E00]

    ; Enable protected mode (CR0.PE = 1)
    mov eax, cr0
    or al, 1
    mov cr0, eax

    ; Far jump to 32-bit code: load CS with selector 0x08
    db 0x66
    db 0xEA
    dd pm_entry
    dw 0x08

boot_drive_save: db 0

[bits 32]
pm_entry:
    ; SMM resume can restore IF=1 after entry_rm's cli.  Mask interrupts here,
    ; before the C prologue runs, so IRQ0 cannot fault through the unset IDT.
    cli

    ; Set up segment registers for 32-bit flat mode
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Stage2's image and BSS occupy 0x0600..~0xE05000.  The old 0x7C00 stack
    ; grew down through the loaded image and corrupted executable code (e.g.
    ; the SSE zeroing loop in dns_dot_init).  Put the stack above the BSS and
    ; keep it 16-byte aligned for the compiler's SSE stack accesses.
    mov esp, 0x00F00000
    and esp, -16

    ; Pass boot drive as first argument without disturbing the call-site
    ; alignment: reserve a 16-byte slot and write the argument into it.
    xor eax, eax
    mov al, [boot_drive_save]
    sub esp, 0x10
    mov [esp], eax
    call stage2_entry
    add esp, 0x10

    ; Should never return
    cli
    hlt

; Stage4/3/kernel are 64-bit binaries.  Stage2 itself is 32-bit code running
; in long-mode compatibility mode, so only this trampoline executes with a
; 64-bit CS.  It lives below 0x8000, clear of every load destination.
[bits 64]
stage2_jump_stage4:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; SysV-style entry alignment for the 64-bit callee: RSP is 16-byte
    ; aligned before call, so the callee observes RSP % 16 == 8.
    mov rsp, 0x0000000000F00000
    mov rax, 0x0000000000020000
    call rax

.hlt_loop:
    hlt
    jmp .hlt_loop
