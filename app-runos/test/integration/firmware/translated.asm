; BIOS CHS must reach LBA 1032192, the first sector above 504 MiB.
bits 16
org 0x7c00
    xor ax, ax
    mov ds, ax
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
