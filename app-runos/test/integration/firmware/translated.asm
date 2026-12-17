; BIOS CHS must reach LBA 1032192, the first sector above 504 MiB.
bits 16
org 0x7c00
    xor ax, ax
    mov ds, ax
    ; Fixed compatibility functions on the same large-disk boot.
    ; A dword selector includes CF9 but must never trigger system reset.
    push dx
    mov eax, 0x80000008
    call config
    cmp eax, 0x06000001
    jne fail
    mov eax, 0x80000808
    call config
    cmp eax, 0x01010001
    jne fail
    add dx, 2
    in ax, dx
    cmp ax, 0x0101
    jne fail
    mov eax, 0x80000804
    call config
    cmp eax, 1
    jne fail
    mov eax, 0x8000083c
    call config
    cmp eax, 14
    jne fail
    mov eax, 0x80001008
    call config
    cmp eax, 0x06010001
    jne fail
    mov eax, 0x80000900
    call config
    cmp eax, -1
    jne fail
    xor eax, eax
    call config
    cmp eax, -1
    jne fail
    pop dx
    mov ah, 8
    int 0x13
    jc fail
    cmp dh, 63
    jne fail
    cmp cx, 0xfdff             ; maximum cylinder 1021 after BIOS reservation
    jne fail

    xor ax, ax
    mov es, ax
    mov di, 0x8000
    mov ax, 0xa55a
    mov cx, 256
    cld
    rep stosw
    mov ax, 0x0301
    call transfer
    mov word [0x8000], 0
    mov ax, 0x0201
    call transfer
    cmp word [0x8000], 0xa55a
    jne fail
    mov si, passed
    jmp report
config:
    mov dx, 0xcf8
    out dx, eax
    mov dx, 0xcfc
    in eax, dx
    ret
transfer:
    mov bx, 0x8000
    mov dx, 0x0080
    mov cx, 0x0041             ; cylinder 256, head 0, sector 1
    int 0x13
    jc fail
    ret
fail:
    mov si, failed
report:
    mov dx, 0x402
.next:
    lodsb
    out dx, al
    cmp al, 10
    jne .next
    cli
    hlt
passed db 'ATA PASS',10
failed db 'ATA FAIL',10
times 510-($-$$) db 0
dw 0xaa55
