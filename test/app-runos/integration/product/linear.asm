bits 16
org 100h

; Use the actual BIOS allocations. Enter flat data addressing for the
; pixel writes. The host test ends this disposable program with a space key.
    mov ax, 0x2401
    int 0x15
    cli
    mov dx, 0xcf8
    mov eax, 0x80001810
    out dx, eax
    mov dx, 0xcfc
    in eax, dx
    and eax, -16
    mov edi, eax
    mov dx, 0xcf8
    mov eax, 0x80001818
    out dx, eax
    mov dx, 0xcfc
    in eax, dx
    and eax, -16
    mov ebx, eax
    mov dx, 0xcf8
    mov eax, 0x80001804
    out dx, eax
    mov dx, 0xcfc
    mov ax, 2
    out dx, ax
    xor eax, eax
    mov ax, cs
    shl eax, 4
    add eax, gdt
    mov [gdtr+2], eax
    lgdt [gdtr]
    sub eax,gdt
    add eax,flat
    mov [entry],eax
    mov eax,cr0
    or al,1
    mov cr0,eax
    jmp dword far [entry]
entry dd 0
    dw 8
align 8
gdt:
    dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff
gdtr:
    dw 23
    dd 0
bits 32
flat:
    mov ax,16
    mov ds,ax
    mov es,ax
    cmp dword [ebx+0x4e0],0x4749
    jne idle
    cld
    mov eax,0xffaa0000
    mov ecx,160000
    rep stosd
    mov eax,0xff00aa00
    mov ecx,160000
    rep stosd
    mov eax,0xff0000aa
    mov ecx,160000
    rep stosd
    mov dword [ebx+0x400],99 << 16
    mov dword [ebx+0x408],(599 << 16) | 627
    mov dword [ebx+0x414],100 << 22
    mov dword [ebx+0x41c],0x03000600
    ; A moving scanline must release the driver's wait for a safe range.
    mov dword [ebx+0x410],0xffff0017
.visible:
    mov eax,[ebx+0x410]
    cmp ax,0x17
    jne idle
    shr eax,16
    cmp eax,627
    ja idle
    cmp eax,600
    jae .visible
.blank:
    cmp word [ebx+0x412],600
    jb .blank
    test byte [ebx+0x418],1
    jz .blank
.wrap:
    cmp byte [ebx+0x413],0
    jne .wrap
    test byte [ebx+0x418],1
    jnz .wrap
    ; Wait for the native probe to confirm the painted window.
poll:
    in al,0x64
    test al,1
    jz poll
    in al,0x60
    cmp al,0x39
    jne poll
    mov dword [ebx+0x41c],0
    mov dx,0xcf9
    mov al,6
    out dx,al
idle:
    hlt
    jmp idle
