; Read-only test MBR for a 100/16/63 fixed disk with zeroed payload.
bits 16
org 0x7c00

%define buffer 0x8000
%define sectors (100 * 16 * 63)

    cli
    xor ax, ax
    mov ss, ax
    mov sp, 0x7c00
    mov ds, ax
    mov es, ax
    cld
    sti

    mov si, buffer
    mov word [si], 0x1a
    mov ah, 0x48
    int 0x13
    jc fail
    cmp dword [buffer+16], sectors
    jne fail
    cmp dword [buffer+20], 0
    jne fail
    cmp word [buffer+24], 512
    jne fail
    mov si, edd
    call report

    ; SeaBIOS reserves the final hard-disk cylinder in AH=08h.
    mov dl, 0x80
    mov ah, 8
    int 0x13
    jc fail
    cmp cx, (98 << 8) | 63
    jne fail
    cmp dh, 15
    jne fail
    mov si, chs
    call report

    cli
    mov si, geometry
    mov cx, 4
.cmos:
    lodsb
    out 0x70, al
    in al, 0x71
    cmp al, [si]
    jne fail
    inc si
    loop .cmos
    mov si, rtc
    call report

    ; Select LBA master. Read the device geometry and LBA sector count.
    mov dx, 0x3f6
    mov al, 2
    out dx, al
    mov dx, 0x1f6
    mov al, 0xe0
    out dx, al
    inc dx
    mov al, 0xec
    out dx, al
    call drq
    xor ax, ax
    mov es, ax
    mov di, buffer
    mov cx, 256
    mov dx, 0x1f0
    rep insw
    cmp word [buffer+2], 100
    jne fail
    cmp word [buffer+6], 16
    jne fail
    cmp word [buffer+12], 63
    jne fail
    cmp dword [buffer+120], sectors
    jne fail
    mov si, identify
    call report

    ; Own INT 76h and enable IRQ14 on the slave and cascade on the master.
    mov dword [0x76*4], irq14
    mov al, 0xbf
    out 0xa1, al
    mov al, 0xfb
    out 0x21, al
    mov dx, 0x3f6
    xor al, al
    out dx, al
    sti
    mov dx, 0x1f2
    mov al, 2
    out dx, al
    inc dx
    dec ax
    out dx, al
    xor al, al
    inc dx
    out dx, al
    inc dx
    out dx, al
    inc dx
    mov al, 0xe0
    out dx, al
    inc dx
    mov byte [ready], 0
    mov al, 0x20
    out dx, al
    mov dx, 0x3f6
    mov cx, 4096
.wait_irq:
    in al, dx
    cmp byte [ready], 1
    loopne .wait_irq
    jne fail
    cli
    call drq
    mov dx, 0x1f0
    in ax, dx
    test ax, ax
    jnz fail
    mov si, interrupt
    call report

    ; Abort with 255 words outstanding in the first block.
    mov dx, 0x3f6
    mov al, 6
    out dx, al
    mov cx, 16
.delay:
    in al, dx
    loop .delay
    mov al, 2
    out dx, al
    mov cx, 4096
.reset:
    in al, dx
    test al, 0x80
    loopnz .reset
    and al, 0xc9
    cmp al, 0x40
    jne fail
    mov dx, 0x1f2
    in al, dx
    cmp al, 1
    jne fail
    inc dx
    in al, dx
    cmp al, 1
    jne fail
    mov si, reset
    call report
    mov si, passed
    jmp finish

irq14:
    push ax
    push dx
    mov dx, 0x1f7
    in al, dx
    inc byte [ready]
    mov al, 0x20
    out 0xa0, al
    out 0x20, al
    pop dx
    pop ax
    iret

drq:
    mov dx, 0x1f7
    mov cx, 4096
.poll:
    in al, dx
    test al, 0x80
    loopnz .poll
    and al, 0x89
    cmp al, 8
    jne fail
    ret

fail:
    mov si, failed
finish:
    call report
    cli
    hlt
report:
    mov dx, 0x402
    mov al, 'A'
    out dx, al
    mov al, 'T'
    out dx, al
    mov al, 'A'
    out dx, al
    mov al, ' '
    out dx, al
.next:
    lodsb
    out dx, al
    cmp al, 10
    jne .next
    ret

geometry db 0x1b,100,0x1c,0,0x1d,16,0x23,63
ready db 0
edd db 'EDD',10
chs db 'CHS',10
rtc db 'CMOS',10
identify db 'ID',10
interrupt db 'IRQ',10
reset db 'RESET',10
passed db 'PASS',10
failed db 'FAIL',10
times 510-($-$$) db 0
dw 0xaa55
