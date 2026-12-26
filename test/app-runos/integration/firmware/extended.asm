bits 16
org 0x7c00
    xor ax, ax
    mov ss, ax
    mov sp, 0x7c00
    mov ds, ax
    mov es, ax
    cld
    sti
    mov si, 0x8000
    mov word [si], 0x1a
    mov dl, 0x80
    mov ah, 0x48
    int 0x13
    jc fail
    cmp dword [0x8010], 0x10000002
    jne fail
    cmp dword [0x8014], 0
    jne fail
    call edd
    cmp word [0x8000], 0xa5a5
    jne fail
    inc dword [dap+8]
    call edd
    cmp word [0x8000], 0x5a5a
    jne fail

    cli
    mov dx, 0x3f6
    mov al, 2
    out dx, al
    mov dx, 0x1f6
    mov al, 0xe0
    out dx, al
    mov al, 0xec
    call read_block
    cmp word [0x8000+217*2], 1
    jne fail
    test word [0x8000+83*2], 0x400
    jz fail
    cmp dword [0x8000+60*2], 0xfffffff
    jne fail
    cmp dword [0x8000+100*2], 0x10000002
    jne fail
    call address
    mov al, 0x34
    call transfer
    mov ax, 0xcccc
.write:
    out dx, ax
    loop .write
    call ready
    mov al, 0xea
    out dx, al
    call ready
    call address
    mov al, 0x24
    call read_block
    cmp word [0x8000], 0xcccc
    jne fail
    mov si, ok
    jmp report
fail:
    mov si, bad
report:
    mov dx, 0x402
.next:
    lodsb
    test al, al
    jz .stop
    out dx, al
    jmp .next
.stop:
    cli
    hlt
    jmp .stop
edd:
    mov si, dap
    mov dl, 0x80
    mov ah, 0x42
    int 0x13
    jc fail
    ret
address:
    mov si, task
    call .half
.half:
    mov dx, 0x1f2
    mov cx, 4
.byte:
    lodsb
    out dx, al
    inc dx
    loop .byte
    ret
read_block:
    call transfer
    mov di, 0x8000
    rep insw
    jmp ready
transfer:
    mov dx, 0x1f7
    out dx, al
    call ready
    test al, 8
    jz fail
    mov dx, 0x1f0
    mov cx, 256
    ret
ready:
    mov dx, 0x1f7
.wait:
    in al, dx
    test al, 0x80
    jnz .wait
    test al, 1
    jnz fail
    ret
align 4
dap: db 16,0
    dw 1,0x8000,0
    dq 0xfffffff
task: db 0,0x10,0,0, 1,1,0,0
ok: db 'ATA EXT',10,'ATA PASS',10,0
bad: db 'ATA FAIL',10,0
times 510-($-$$) db 0
dw 0xaa55
