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

    ; A drive select on the unwired channel must not echo on reads.
    mov dx, 0x176
    mov al, 0xa0
    out dx, al
    mov dx, 0x170
    mov cx, 8
secondary:
    in al, dx
    cmp al, 0xff
    jne failed
    inc dx
    loop secondary
    mov dx, 0x376
    in al, dx
    cmp al, 0xff
    jne failed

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
    check 0x80001808, 0x03000000
    ; 4 GiB profile. SeaBIOS must fit the 256 MiB aperture above RAM,
    ; while VBE advertises exactly 129 MiB in 64 KiB blocks.
    select 0x80001810
    in eax, dx
    and eax, 0xfffffff0
    cmp eax, 0xe0000000
    jne failed
    select 0x8000181c
    in eax, dx
    test eax, 0xfff
    jnz failed
    cmp eax, 0xf0000000
    jb failed
    cmp eax, 0xfebff000
    ja failed
    mov di, buffer
    mov ax, 0x4f00
    int 0x10
    cmp ax, 0x004f
    jne failed
    cmp word [buffer+18], 129*16
    jne failed
    check 0x80002000, 0x71138086
    check 0x80002040, 0x601
    check 0x80002080, 1
    check 0x80002800, 0x00055255
    check 0x80002808, 0x0c031010
    ; Slot 6 belongs to the optional host optical controller.
    select 0x80003000
    in eax, dx
    cmp eax, -1
    je no_scsi
    cmp eax, 0x20201022
    jne failed
    check 0x80003008, 0x01000010
no_scsi:
    check 0x80003800, -1
    check 0x80004000, 0x12298086
    check 0x80004008, 0x02000003
    check 0x8000402c, 0x005c1014
    check 0x80000900, -1
    check 0x80010000, -1
    check 0x00000800, -1

    select 0x80000804
    mov ax, 7
    out dx, ax
    in ax, dx
    cmp ax, 5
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

    check 0x80000808, 0x01018001
    select 0x80000820
    mov eax, 0xc401
    out dx,eax
    check 0x80000820, 0xc401
    mov dx, 0xc402
    in al, dx
    test al, 7
    jnz failed

    ; A20 on, one 512-byte descriptor inside this DOS process.
    in al, 0x92
    and al, 0xfe
    or al, 2
    out 0x92, al
    xor eax, eax
    mov ax, ds
    shl eax, 4
    add eax, prd
    mov dx, 0xc404
    out dx, eax
    add eax, buffer - prd
    mov [prd], eax

    ; Exercise unused pre-partition LBA 1 on the disposable test copy.
    cld
    mov di, buffer
    mov cx, 256
.fill:
    mov ax, cx
    stosw
    loop .fill
    mov bx, 0x01ca
    call issue
    mov di, buffer
    mov cx, 256
    xor ax, ax
    rep stosw
    mov bx, 0x09c8
    call issue
    mov si, buffer
    mov cx, 256
.verify:
    lodsw
    cmp ax, cx
    jne failed
    loop .verify
    ; Wrong direction aborts before scatter. Acknowledge both latches.
    mov bx, 0x01c8
    call issue
    ; Leave Start armed without a task. CF9 and host reset must clear it.
    mov dx, 0xc400
    mov al, 1
    out dx, al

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

issue:
    mov dx, 0x1f6
    mov al, 0xe0
    out dx, al
    mov dx, 0x1f2
    mov al, 1
    out dx, al
    inc dx
    out dx, al
    xor al, al
    inc dx
    out dx, al
    inc dx
    out dx, al
    mov dx, 0x1f7
    mov al, bl
    out dx, al
    mov dx, 0xc400
    mov al, bh
    out dx, al
    add dx, 2
    xor cx, cx
.wait:
    in al, dx
    test al, 1
    loopnz .wait
    and al, 7
    mov ah, 4
    cmp bx, 0x01c8
    jne .check
    mov ah, 6
.check:
    cmp al, ah
    jne failed
    out dx, al
    in al, dx
    test al, 7
    jnz failed
    sub dx, 2
    xor al, al
    out dx, al
    mov dx, 0x1f7
    in al, dx
    and al, 0x89
    shr ah, 1
    and ah, 1
    cmp al, ah
    jne failed
    ret
align 4
prd dd 0, 0x80000200
buffer times 512 db 0
