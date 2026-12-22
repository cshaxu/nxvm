bits 16
org 0
    dw 0xaa55
    db 8
    jmp short init
    times 32-($-$$) db 0
; SeaBIOS runs this extension after the pinned VGA POST. Retain the
; previous vector in our own shadow. Never chain into an unwritable slot.
init:
    pushf
    cli
    pushad
    push ds
    mov al,0
    call pci_read
    cmp eax,0x00045255
    jne .done
    xor ax,ax
    mov ds,ax
    mov eax,[0x40]
    mov [cs:chain],eax
    cmp eax,[cs:chain]
    jne .done
    mov word [0x40],service
    mov [0x42],cs
.done:
    pop ds
    popad
    popf
    retf
chain: dd 0

; AL = configuration offset, EAX = dword. Preserve the caller's selector.
pci_read:
    push edx
    push ebx
    movzx ebx,al
    or ebx,0x80001800
    mov dx,0xcf8
    in eax,dx
    xchg eax,ebx
    out dx,eax
    mov dx,0xcfc
    in eax,dx
    xchg eax,ebx
    mov dx,0xcf8
    out dx,eax
    mov eax,ebx
    pop ebx
    pop edx
    ret

service:
    pushf
    cld
    cmp ah,0x4f
    je .vbe
    test ah,ah
    jnz .legacy
    pushad
    call port
    jc .skip
    xor eax,eax
    out dx,eax
.skip:
    popad
.legacy:
    popf
    jmp far [cs:chain]
.vbe:
    popf
    cld
    cmp al,0xf0
    je register_mode
    cmp al,0
    je info
    cmp al,1
    je describe
    cmp al,2
    je select_mode
    cmp al,3
    je current
    cmp al,4
    je state
    cmp al,0x15
    je monitor
    cmp al,8
    je dac
    cmp al,6
    je pitch
    cmp al,7
    je origin
    cmp al,9
    je palette
fail:
    mov ax,0x014f
    iret
ok:
    mov ax,0x004f
    iret

; Firmware only uses the live BAR1 I/O address, not a fixed legacy port.
port:
    mov al,4
    call pci_read
    and al,3
    cmp al,3
    jne .bad
    mov al,0x14
    call pci_read
    and ax,-4
    cmp ax,0xc000
    jb .bad
    cmp ax,0xd000
    jae .bad
    mov dx,ax
    clc
    ret
.bad:
    stc
    ret

; NT5 VideoPort without ES:DI services. Return a read-only descriptor
; from the same mode list and preferred timing used for 4F01 and DDC.
register_mode:
    cmp bx,0x5256
    jne fail
    cmp cx,(geometry-numbers-2)/2
    jae fail
    push ds
    push cs
    pop ds
    push cx
    call preferred
    mov edi,[si]
    pop si
    shl si,1
    movzx ebx,word [numbers+si]
    shl si,1
    mov ecx,[geometry+si]
    mov al,0x10
    call pci_read
    and eax,-16
    mov edx,eax
    mov si,0x5642
    pop ds
    jmp ok

info:
    pushad
    mov cx,128
    cmp dword [es:di],'VBE2'
    jne .clear
    mov cx,256
.clear:
    push di
    xor ax,ax
    rep stosw
    pop di
    mov dword [es:di],'VESA'
    mov word [es:di+4],0x0300
    mov word [es:di+6],brand
    mov [es:di+8],cs
    mov word [es:di+14],numbers
    mov [es:di+16],cs
    mov word [es:di+18],256
    mov word [es:di+20],0x0300
    mov word [es:di+22],brand
    mov [es:di+24],cs
    mov word [es:di+26],product
    mov [es:di+28],cs
    mov word [es:di+30],revision
    mov [es:di+32],cs
    popad
    jmp ok

; BX selects a mode. Return packed geometry in EAX.
lookup:
    and bx,0x3fff
    xor si,si
.next:
    cmp word [cs:numbers+si],-1
    je .bad
    cmp [cs:numbers+si],bx
    je .found
    add si,2
    jmp .next
.found:
    shl si,1
    mov eax,[cs:geometry+si]
    clc
    ret
.bad:
    stc
    ret

describe:
    pushad
    mov bx,cx
    call lookup
    jc invalid
    mov ebx,eax
    push di
    xor ax,ax
    mov cx,128
    rep stosw
    pop di
    mov word [es:di],0x00db
    mov eax,ebx
    and ax,4095
    mov [es:di+18],ax
    mov ecx,ebx
    shr ecx,12
    and cx,4095
    mov [es:di+20],cx
    mov word [es:di+22],0x1008
    mov byte [es:di+24],1
    shr ebx,24
    mov [es:di+25],bl
    mov byte [es:di+27],4
    mul bx
    shr ax,3
    mov [es:di+16],ax
    mov [es:di+50],ax
    movzx ecx,cx
    movzx eax,ax
    imul ecx,eax
    mov eax,0x1000000
    xor edx,edx
    div ecx
    dec ax
    mov [es:di+53],al
    cmp bl,8
    je .bar
    mov byte [es:di+27],6
    mov eax,0x05060b05
    mov edx,0x00000005
    cmp bl,16
    je .mask
    mov eax,0x08081008
    mov edx,0x18080008
.mask:
    mov [es:di+31],eax
    mov [es:di+35],edx
    mov [es:di+54],eax
    mov [es:di+58],edx
.bar:
    mov al,0x10
    call pci_read
    and eax,-16
    jz invalid
    mov [es:di+40],eax
    popad
    jmp ok

select_mode:
    cmp bx,0x80
    jae .extended
    xor ah,ah
    mov al,bl
    int 0x10
    jmp ok
.extended:
    pushad
    call port
    jc invalid
    test bx,0x4000
    jz invalid
    test bx,0x3800
    jnz invalid
    mov cx,bx
    call lookup
    jc invalid
    test cx,0x8000
    jnz .set
    bts eax,31
.set:
    out dx,eax
    btr eax,31
    mov ecx,eax
    in eax,dx
    cmp eax,ecx
    jne invalid
    popad
    jmp ok
invalid:
    popad
    jmp fail
current:
    push eax
    push dx
    push si
    call port
    jc .legacy
    in eax,dx
    xor si,si
.next:
    cmp word [cs:numbers+si],-1
    je .legacy
    shl si,1
    cmp eax,[cs:geometry+si]
    je .found
    shr si,1
    add si,2
    jmp .next
.found:
    shr si,1
    mov bx,[cs:numbers+si]
    or bx,0x4000
    jmp .done
.legacy:
    mov ah,0x0f
    int 0x10
    movzx bx,al
.done:
    pop si
    pop dx
    pop eax
    jmp ok
pitch:
    pushad
    mov bp,sp
    call port
    jc invalid
    in eax,dx
    test eax,eax
    jz invalid
    mov esi,eax
    shr esi,27
    add dx,4
    cmp bl,3
    je .max
    cmp bl,1
    je .read
    movzx eax,cx
    test bl,bl
    jz .set
    cmp bl,2
    jne invalid
    lea eax,[eax+esi-1]
    call divide
.set:
    mov edi,eax
    out dx,eax
    in eax,dx
    cmp edi,eax
    jne invalid
    jmp .result
.read:
    in eax,dx
    jmp .result
.max:
    shr eax,12
    and eax,4095
    mov ecx,eax
    mov eax,0x1000000
    xor edx,edx
    div ecx
    cmp eax,65535
    jbe .convert
    mov eax,65535
.convert:
    call divide
.result:
    mov [ss:bp+24],ax
    imul eax,esi
    mov [ss:bp+16],ax
    mov ecx,eax
    mov eax,0x1000000
    xor edx,edx
    div ecx
    cmp eax,65535
    jbe .lines
    mov ax,65535
.lines:
    mov [ss:bp+20],ax
    popad
    jmp ok
divide:
    push edx
    xor edx,edx
    div esi
    pop edx
    ret

dac:
    cmp bl,1
    je .read
    cmp bx,0x0600
    jne fail
.read:
    mov bh,6
    jmp ok
origin:
    pushad
    mov bp,sp
    movzx edi,dx
    call port
    jc invalid
    in eax,dx
    test eax,eax
    jz invalid
    add dx,4
    in eax,dx
    mov esi,eax
    add dx,4
    cmp bl,1
    je .get
    test bl,bl
    jnz invalid
    movzx ecx,cx
    cmp ecx,esi
    jae invalid
    imul eax,edi
    add eax,ecx
    jc invalid
    mov ecx,eax
    out dx,eax
    in eax,dx
    cmp eax,ecx
    jne invalid
    popad
    jmp ok
.get:
    in eax,dx
    xor edx,edx
    div esi
    mov [ss:bp+24],dx
    mov [ss:bp+20],ax
    mov byte [ss:bp+17],0
    popad
    jmp ok

; VBE extension state (CX bit 3), one 64-byte block. Unsupported
; combinations must not report successful VGA register restoration.
state:
    cmp cx,8
    jne fail
    test dl,dl
    jnz .transfer
    mov bx,1
    jmp ok
.transfer:
    pushad
    mov cl,dl
    call port
    jc invalid
    cmp cl,1
    jne .restore
    mov dword [es:bx],'RVST'
    in eax,dx
    mov [es:bx+4],eax
    add dx,4
    in eax,dx
    mov [es:bx+8],eax
    add dx,4
    in eax,dx
    mov [es:bx+12],eax
    popad
    jmp ok
.restore:
    cmp cl,2
    jne invalid
    cmp dword [es:bx],'RVST'
    jne invalid
    add bx,4
    mov cx,3
.next:
    mov eax,[es:bx]
    btr eax,31
    out dx,eax
    in eax,dx
    cmp eax,[es:bx]
    jne invalid
    add dx,4
    add bx,4
    loop .next
    popad
    jmp ok

; The indexed scanout shares the VGA DAC. VBE buffers use B,G,R,pad.
palette:
    pushad
    mov ax,dx
    add ax,cx
    jc invalid
    cmp ax,256
    ja invalid
    jcxz .done
    mov al,dl
    mov dx,0x3c8
    cmp bl,1
    je .read
    test bl,bl
    jnz invalid
    out dx,al
    inc dx
.write:
    mov al,[es:di+2]
    out dx,al
    mov al,[es:di+1]
    out dx,al
    mov al,[es:di]
    out dx,al
    add di,4
    loop .write
    jmp .done
.read:
    dec dx
    out dx,al
    mov dx,0x3c9
.next:
    in al,dx
    mov [es:di+2],al
    in al,dx
    mov [es:di+1],al
    in al,dx
    mov [es:di],al
    mov byte [es:di+3],0
    add di,4
    loop .next
.done:
    popad
    jmp ok
monitor:
    test cx,cx
    jnz fail
    test bl,bl
    jnz .read
    mov bx,2
    jmp ok
.read:
    cmp bl,1
    jne fail
    test dx,dx
    jnz fail
    pushad
    push ds
    push cs
    pop ds
    mov si,edid
    mov cx,64
    rep movsw
    call preferred
    add si,4
    sub di,74
    mov cx,9
    rep movsw
    sub di,72
    xor al,al
    mov cx,127
.sum:
    sub al,[es:di]
    inc di
    loop .sum
    mov [es:di],al
    pop ds
    popad
    jmp ok

preferred:
    ; Select the largest complete timing fitting the host client area.
    call port
    jc .default
    add dx,12
    in eax,dx
    and eax,0x3fffffff ; strip live viewport and interrupt flags
    jnz .fit
.default:
    mov eax,(768 << 16) | 1024
.fit:
    mov ebx,eax
    shr ebx,16
    mov si,timings
.choose:
    cmp [si],ax
    ja .smaller
    cmp [si+2],bx
    jbe .done
.smaller:
    add si,22
    cmp si,last_timing
    jb .choose
.done:
    ret

timings:
    dw 1920,1080,14850
    db 128,24,0x71,56,45,0x40,88,44,0x45,0,0x52,0x0e,0x11,0,0,0x1e
    dw 1280,1024,10800
    db 0,152,0x51,0,42,0x40,48,112,0x13,0,0x52,0x0e,0x11,0,0,0x1e
    dw 1024,768,6500
    db 0,64,0x41,0,38,0x30,24,136,0x36,0,0x52,0x0e,0x11,0,0,0x18
    dw 800,600,4000
    db 32,0,0x31,88,28,0x20,40,128,0x14,0,0x52,0x0e,0x11,0,0,0x1e
last_timing:
    dw 640,480,2518
    db 128,160,0x20,224,45,0x10,16,96,0xa2,0,0x52,0x0e,0x11,0,0,0x18

brand db 'RunOS',0
product db 'RunVid Linear',0
revision db '3.0',0
%macro modes 0
    mode 0x101,640,480,8
    mode 0x103,800,600,8
    mode 0x105,1024,768,8
    mode 0x107,1280,1024,8
    mode 0x111,640,480,16
    mode 0x114,800,600,16
    mode 0x117,1024,768,16
    mode 0x11a,1280,1024,16
    mode 0x140,640,480,32
    mode 0x141,800,600,32
    mode 0x142,1024,768,32
    mode 0x143,1280,1024,32
    mode 0x144,1920,1080,32
%endmacro
%macro mode 4
    dw %1
%endmacro
numbers:
    modes
    dw -1
%unmacro mode 4
%macro mode 4
    dd %2 | (%3 << 12) | (%4 << 24)
%endmacro
geometry:
    modes
edid:

    db 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00
    db 0x4a, 0xae, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00
    db 0x01, 0x0a, 0x01, 0x03, 0x08, 0x22, 0x1b, 0x78
    db 0x0a, 0xee, 0x91, 0xa3, 0x54, 0x4c, 0x99, 0x26
    db 0x0f, 0x50, 0x54, 0x21, 0x08, 0x00, 0x01, 0x01
    db 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01
    db 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x30, 0x2a
    db 0x00, 0x98, 0x51, 0x00, 0x2a, 0x40, 0x30, 0x70
    db 0x13, 0x00, 0x52, 0x0e, 0x11, 0x00, 0x00, 0x1e
    db 0x00, 0x00, 0x00, 0xfd, 0x00, 0x32, 0x4b, 0x1e
    db 0x51, 0x0f, 0x00, 0x0a, 0x20, 0x20, 0x20, 0x20
    db 0x20, 0x20, 0x00, 0x00, 0x00, 0xfc, 0x00, 0x52
    db 0x75, 0x6e, 0x4f, 0x53, 0x20, 0x31, 0x32, 0x38
    db 0x30, 0x0a, 0x20, 0x20, 0x00, 0x00, 0x00, 0x10
    db 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    db 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    times 4096-($-$$) db 0
