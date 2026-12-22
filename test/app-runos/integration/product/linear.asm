bits 16
org 100h

; Use the actual BIOS allocations. Enter flat data addressing for the
; pixel writes. The host test ends this disposable program with a space key.
    mov ax,0x2401
    int 0x15
    mov di,buffer
    mov dword [di],'VBE2'
    mov ax,0x4f00
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp dword [di],'VESA'
    jne failed
    mov ax,0x4f15
    mov bx,1
    xor cx,cx
    xor dx,dx
    int 0x10
    cmp ax,0x4f
    jne failed
    xor al,al
    mov cx,128
    mov si,di
.sum:
    add al,[si]
    inc si
    loop .sum
    test al,al
    jnz failed
    cmp dword [di],0xffffff00
    jne failed
    ; The register-only NT5 transport must describe the same 32-bit LFB.
    mov ax,0x4ff0
    mov bx,0x5256
    mov cx,9
    push di
    int 0x10
    pop di
    cmp ax,0x4f
    jne failed
    cmp si,0x5642
    jne failed
    cmp bx,0x141
    jne failed
    cmp ecx,(32<<24)|(600<<12)|800
    jne failed
    mov [save],edx
    ; Check every advertised linear mode against its pitch and color layout.
    mov si,modes
    mov bp,13
.next:
    lodsw
    mov cx,ax
    mov ax,0x4f01
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp word [di],0xdb
    jne failed
    cmp dword [di+40],0
    je failed
    movzx ax,byte [di+25]
    mul word [di+18]
    shr ax,3
    cmp ax,[di+50]
    jne failed
    cmp ax,[di+16]
    jne failed
    or cx,0x4000
    mov bx,cx
    mov ax,0x4f02
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f03
    int 0x10
    cmp bx,cx
    jne failed
    mov ax,0x4f06
    mov bl,1
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp bx,[di+16]
    jne failed
    cmp cx,[di+18]
    jne failed
    dec bp
    jnz .next
    mov dword [di],0x00112233
    mov dx,20
    mov cx,1
    xor bx,bx
    mov ax,0x4f09
    int 0x10
    cmp ax,0x4f
    jne failed
    mov dword [di],0
    mov bl,1
    mov ax,0x4f09
    int 0x10
    cmp dword [di],0x00112233
    jne failed
    mov ax,0x4f01
    mov cx,0x141
    int 0x10
    cmp ax,0x4f
    jne failed
    mov eax,[save]
    cmp [di+40],eax
    jne failed
    cmp word [di+16],3200
    jne failed
    cmp dword [di+18],(600<<16)|800
    jne failed
    cmp byte [di+25],32
    jne failed
    mov ax,0x4f02
    mov bx,0x4141
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f03
    int 0x10
    cmp bx,0x4141
    jne failed
    mov ax,3
    int 0x10
    mov ax,0x4f03
    int 0x10
    cmp bx,3
    jne failed
    mov ax,0x4f02
    mov bx,0x4141
    int 0x10
    cmp ax,0x4f
    jne failed
    ; A wider logical line, second page and extension state round trip.
    mov ax,0x4f06
    xor bx,bx
    mov cx,832
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp bx,3328
    jne failed
    mov ax,0x4f07
    xor bx,bx
    mov cx,32
    mov dx,600
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f04
    mov cx,8
    xor dx,dx
    int 0x10
    cmp bx,1
    jne failed
    mov ax,0x4f04
    mov bx,save
    mov dl,1
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f02
    mov bx,0x4142
    int 0x10
    mov ax,0x4f04
    mov cx,8
    mov bx,save
    mov dl,2
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f07
    mov bx,1
    int 0x10
    cmp cx,32
    jne failed
    cmp dx,600
    jne failed
    mov edi,[buffer+40]
    add edi,(832*600+32)*4
    cli
    jmp ready
failed:
    int 0x20
ready:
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
    cld
    mov ebx,600
.line:
    mov eax,0xffaa0000
    cmp ebx,400
    ja .fill
    mov eax,0xff00aa00
    cmp ebx,200
    ja .fill
    mov eax,0xff0000aa
.fill:
    mov ecx,800
    rep stosd
    add edi,32*4
    dec ebx
    jnz .line
    ; Wait for the native probe to confirm the painted window.
poll:
    in al,0x64
    test al,1
    jz poll
    in al,0x60
    cmp al,0x39
    jne poll
    mov dx,0xcf9
    mov al,6
    out dx,al
idle:
    hlt
    jmp idle

modes dw 0x111,0x114,0x117,0x11a,0x140,0x141,0x142,0x143,0x144,0x101,0x103,0x105,0x107
save times 64 db 0
buffer times 512 db 0
