bits 16
org 0x1000
    cli
    lgdt [gdtr]
    mov eax, cr0
    or al, 1
    mov cr0, eax
    jmp 8:flat
align 8
gdt:
    dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff
gdtr:
    dw 23
    dd gdt

bits 32
%macro config 2
    mov dx, 0xcf8
    mov eax, slot + %1
    out dx, eax
    mov dx, 0xcfc
    mov eax, %2
    out dx, eax
%endmacro
%macro check 1
    in eax, dx
    cmp eax, %1
    jne failed
%endmacro
flat:
    mov ax, 16
    mov ds, ax
    ; No storage attached. Bridge and display remain discoverable across the hole.
    mov dx, 0xcf8
    mov eax, 0x80000800
    out dx, eax
    mov dx, 0xcfc
    check -1
    mov dx, 0xcf8
    mov eax, 0x80001000
    out dx, eax
    mov dx, 0xcfc
    check 0x00035255
%define slot 0x80001800
    config 0x10, -1
    check 0xff000008
    config 0x10, 0xe4000000
    config 0x18, -1
    check 0xffffffe1
    config 0x18, 0xc300
    check 0xc301
    config 0x1c, -1
    check 0xfffff000
    config 0x1c, 0xf0000000
    config 0x14, 0xc200
    check 0xc201
    config 4, 3
    mov dword [0xe4000000], 0xff123456
    mov dword [0xe4800000], 0x12345678
    cmp dword [0xe4800000], 0x12345678
    jne failed
    config 0x10, 0xe8000000
    cmp dword [0xe8000000], 0xff123456
    jne failed
    config 4, 0
    config 4, 2
    mov dword [0xe8000000 + 800*600*4 - 4], 0xabcdef
    ; Scroll across the last two rows, keeping both rectangle guards.
    mov ax, 16
    mov es, ax
    mov ebx, 0xe8000000 + 800*600*4 - 3212
    mov dword [ebx], 0x111111
    mov dword [ebx+4], 0x222222
    mov dword [ebx+8], 0x333333
    mov dword [ebx+12], 0x444444
    mov dword [ebx+16], 0x555555
    lea esi, [ebx+8]
    lea edi, [ebx+12]
    mov ecx, 2
    std
    rep movsd
    cld
    cmp dword [ebx+12], 0x333333
    jne failed
    lea esi, [ebx+8]
    lea edi, [ebx+4]
    mov ecx, 2
    rep movsd
    cmp dword [ebx+4], 0x222222
    jne failed
    cmp dword [ebx+8], 0x333333
    jne failed
    cmp dword [ebx], 0x111111
    jne failed
    cmp dword [ebx+16], 0x555555
    jne failed
    config 4, 3
    mov dx, 0xc200
    mov eax, (32 << 24) | (600 << 12) | 800
    out dx, eax
    check (32 << 24) | (600 << 12) | 800
    mov dx, 0xc304
    check 16666667
    mov eax, 20000000
    out dx, eax
    check 20000000
    mov eax, 1
    out dx, eax
    check 20000000
%define slot 0x80002000
    config 0x10, -1
    check 0xfffff008
    config 0x14, -1
    check 0xfffffff1
    config 0x10, 0xe0000123
    check 0xe0000008
    config 0x14, 0xc007
    check 0xc001
    config 4, 7
    check 7
    mov byte [0xe0000000], 0x35
    mov dx, 0xc000
    in al, dx
    cmp al, 0x35
    jne failed
    mov al, 0x63
    out dx, al
    cmp byte [0xe0000000], 0x63
    jne failed

    ; An overlapping second I/O BAR must leave the first owner in place.
    config 0x18, 0xc000
    mov dx, 0xc000
    in al, dx
    cmp al, 0x63
    jne failed
    config 0x18, 0x1f0
    config 0x14, 0xc100
    mov dx, 0xc000
    in al, dx
    cmp al, 0xff
    jne failed
    config 0x10, 0xe0000000
    add dx, 2
    mov ax, 0xe100
    out dx, ax
    cmp byte [0xe1000000], 0x63
    jne failed
    config 4, 0
    mov dx, 0xc100
    in al, dx
    cmp al, 0xff
    jne failed
    config 4, 7
    mov dx, 0xc100
    in al, dx
    cmp al, 0x63
    jne failed
    ; Initialize the AT pair. Slave IRQ11 is vector 73h.
    mov al, 0x11
    out 0x20, al
    out 0xa0, al
    mov al, 8
    out 0x21, al
    mov al, 0x70
    out 0xa1, al
    mov al, 4
    out 0x21, al
    mov al, 2
    out 0xa1, al
    mov al, 1
    out 0x21, al
    out 0xa1, al
    ; A guest doorbell must yield before the upload. Read the slave IRR
    ; and the completed fence from guest code, then return to legacy mode.
%define slot 0x80001800
    config 4, 7
    mov dword [0xf0000000], 1
    cmp dword [0xf0000000], 0x80000001
    jne failed
    mov dword [0xf0000004], 2
    mov dword [0xf000000c], upload
    cmp dword [0xf0000008], 2
    jne failed
    cmp dword [0xf0000010], 1
    jne failed
    cmp dword [0xe8000050], 0xaabbccdd
    jne failed
    mov al, 0x0a
    out 0xa0, al
    in al, 0xa0
    test al, 8
    jz failed
    mov dword [0xf0000008], 2
    mov dword [0xf000000c], fill
    cmp dword [0xf0000008], 2
    jne failed
    cmp dword [0xe8000054], 0x76543210
    jne failed
    mov dword [0xf0000008], 2
    mov dword [0xf000000c], blit
    cmp dword [0xe8000070], 0x76543210
    jne failed
    mov dword [0xf0000008], 2
    mov dword [0xf000000c], readback
    cmp dword [0xf0000010], 4
    jne failed
    cmp dword [pixel], 0x76543210
    jne failed
    mov dword [0xf0000008], 2
    mov dword [0xe8000070], 0
    mov dword [0xf0000018], 2
    mov dword [0xf000000c], fill
    cmp dword [0xe8000070], 0x76543210
    jne failed
    mov dword [0xf0000008], 2
    mov dword [0xf0000018], 0
    mov dword [0xf000000c], 0
    cmp dword [0xf0000010], 6
    jne failed
    mov dword [0xf0000008], 2
    mov dword [0xf0000000], 0
    config 4, 3
    ; Leave the test endpoint selected for the subsequent master-disable test.
    mov dx, 0xcf8
    mov eax, 0x80002004
    out dx, eax
    mov byte [0x500], 1
failed:
    hlt
align 4
upload dd 1, 36, 1, pixel, 80, 4, 0, 0, 0
fill dd 1, 36, 3, 0x76543210, 80, 8, 0, 0, 0
blit dd 1, 36, 4, 80, 96, 4, 2, 16, 4
readback dd 1, 36, 2, pixel, 112, 4, 0, 0, 0
pixel dd 0xaabbccdd
