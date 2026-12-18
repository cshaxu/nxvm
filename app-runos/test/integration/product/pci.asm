bits 16
org 100h

%macro select 1
    mov dx, 0xcf8
    mov eax, %1
    out dx, eax
    mov dx, 0xcfc
%endmacro

%macro check 2
    select %1
    in eax, dx
    cmp eax, %2
    jne failed
%endmacro

    check 0x80000000, 0x00015255
    check 0x80000800, 0x00025255
    xor eax, eax
    out dx, eax
    add dx, 2
    in ax, dx
    cmp ax, 2
    jne failed
    check 0x80001000, 0x00035255
    check 0x80001800, 0x00045255
    check 0x80001808, 0x03800001
    check 0x80002000, -1
    check 0x80000900, -1
    check 0x80010000, -1
    check 0x00000800, -1

    check 0x80000804, 1
    mov ax, 7
    out dx, ax
    in ax, dx
    cmp ax, 1
    jne failed
    check 0x8000080c, 0
    mov eax, 0xffff0010
    out dx, eax
    inc dx
    mov al, 0xff
    out dx, al
    check 0x8000080c, 16
    mov ax, 0xff20
    out dx, ax
    in al, dx
    cmp al, 32
    jne failed
    select 0x8000083c
    mov al, 11
    out dx, al
    check 0x8000083c, 11

    mov dx, success
    mov ah, 9
    int 0x21
    xor ah, ah
    int 0x16
    mov dx, 0xcf9
    mov al, 6
    out dx, al
failed:
    mov dx, failure
    mov ah, 9
    int 0x21
    mov ax, 0x4c01
    int 0x21
success db 'PCI CHECKED',13,10,'$'
failure db 'PCI FAILED',13,10,'$'
