; RunOS test-only ISA option ROM. The build sets byte 511 for sum8 = 0.
bits 16
org 0

dw 0xaa55
db 1
jmp short start
times 32-($-$$) db 0         ; no PCI or PnP headers

start:
    ; ROM discovery precedes the final memory map. Query at the INT 19h
    ; boundary instead, then chain to the original BIOS bootstrap.
    pushf
    cli
    push ds
    push eax
    xor ax, ax
    mov ds, ax
    mov eax, [0x19*4]
    mov [0x500], eax
    mov word [0x19*4], probe
    mov [0x19*4+2], cs
    pop eax
    pop ds
    popf
    retf

probe:
    pushfd
    pushad
    push ds
    push es
    push cs
    pop ds
    cld

    ; COM1, divisor 1, 8N1, polled output with FIFO and loopback off.
    mov dx, 0x3fb
    mov al, 0x80
    out dx, al
    mov dx, 0x3f8
    mov al, 1
    out dx, al
    inc dx
    xor al, al
    out dx, al
    mov dx, 0x3fb
    mov al, 3
    out dx, al
    mov dx, 0x3f9
    xor al, al
    out dx, al
    inc dx
    out dx, al
    mov dx, 0x3fc
    out dx, al

    mov si, progress
    call puts
    mov ax, 0xe801
    int 0x15
    jc failed
    call hex16
    mov al, '/'
    call putc
    mov ax, bx
    call hex16

    ; Walk 20-byte E820 records using ES:DI on our stack. Report the
    ; highest end-exclusive address of usable memory below 4 GiB.
    mov si, map_label
    call puts
    push ss
    pop es
    sub sp, 20
    mov di, sp
    xor ebx, ebx
    xor ebp, ebp
    mov si, 128
.next:
    mov eax, 0xe820
    mov edx, 0x534d4150
    mov ecx, 20
    int 0x15
    jc .bad_map
    cmp eax, 0x534d4150
    jne .bad_map
    cmp ecx, 20
    jb .bad_map
    cmp dword [es:di+16], 1
    jne .skip
    mov eax, [es:di+4]
    or eax, [es:di+12]
    jnz .skip
    mov eax, [es:di]
    add eax, [es:di+8]
    jc .skip
    cmp eax, ebp
    jbe .skip
    mov ebp, eax
.skip:
    test ebx, ebx
    jz .done
    dec si
    jnz .next
.bad_map:
    add sp, 20
    jmp failed
.done:
    add sp, 20
    mov eax, ebp
    shr eax, 16
    call hex16
    mov ax, bp
    call hex16
    jmp finish
failed:
    mov si, error
    call puts
finish:
    mov al, 10
    call putc
    call drain
    xor ax, ax
    mov ds, ax
    mov eax, [0x500]
    mov [0x19*4], eax
    pop es
    pop ds
    popad
    popfd
    int 0x19
    iret

puts:
    lodsb
    test al, al
    jz .done
    call putc
    jmp puts
.done:
    ret

hex16:
    mov cx, 4
.next:
    rol ax, 4
    push ax
    and al, 15
    cmp al, 10
    jb .digit
    add al, 'A'-'0'-10
.digit:
    add al, '0'
    call putc
    pop ax
    loop .next
    ret

putc:
    push ax
    call drain
    pop ax
    mov dx, 0x3f8
    out dx, al
    ret

drain:
    push cx
    mov cx, 4096
    mov dx, 0x3fd
.poll:
    in al, dx
    test al, 0x40
    loopz .poll
    pop cx
    ret

progress db 'MEM START', 10, 'E801=', 0
map_label db 10, 'E820=', 0
error db 'ERROR', 0

times 512-($-$$) db 0
