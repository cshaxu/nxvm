; The host must see this VGA row before it can release the split trace.
bits 16
org 0x7c00
    xor ax, ax
    mov ds, ax
    cld
    mov dx, 0x402
    mov si, prefix
    mov cx, 4
    call emit
    mov ax, 0xb800
    mov es, ax
    xor di, di
    mov ah, 7
    mov si, label_text
    mov cx, label_end - label_text
.next:
    lodsb
    stosw
    loop .next
    sti
    xor ax, ax
    int 0x16
    mov dx, 0x402
    mov si, passed
    mov cx, 5
    call emit
    cli
    hlt
emit:
    lodsb
    out dx, al
    loop emit
    ret
prefix db 'ATA '
label_text db 'TRACE-WAIT'
label_end:
passed db 'PASS', 10
times 510-($-$$) db 0
dw 0xaa55
