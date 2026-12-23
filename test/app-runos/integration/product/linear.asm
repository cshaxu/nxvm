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
    ; Distinct first and last VRAM banks, including both endpoints.
    mov ax,0x4f02
    mov bx,0x101
    int 0x10
    cmp ax,0x4f
    jne failed
    push es
    push word 0xa000
    pop es
    mov byte [es:0],0x61
    mov byte [es:0xffff],0x29
    mov ax,0x4f05
    xor bx,bx
    mov dx,255
    int 0x10
    cmp ax,0x4f
    jne failed
    mov byte [es:0xffff],0x74
    mov ax,0x4f05
    mov dx,256
    int 0x10
    cmp ax,0x014f
    jne failed
    mov ax,0x4f05
    mov bx,0x100
    int 0x10
    cmp dx,255
    jne failed
    mov ax,0x4f05
    xor bx,bx
    xor dx,dx
    int 0x10
    cmp byte [es:0],0x61
    jne failed
    cmp byte [es:0xffff],0x29
    jne failed
    ; Only the selected bank is visible while PCI memory decode is on.
    mov dx,0xcf8
    in eax,dx
    push eax
    mov eax,0x80001804
    out dx,eax
    mov dx,0xcfc
    in al,dx
    push ax
    and al,0xfd
    out dx,al
    mov byte [es:0],0x95
    pop ax
    out dx,al
    mov dx,0xcf8
    pop eax
    out dx,eax
    cmp byte [es:0],0x61
    jne failed
    pop es
    ; Six-bit VGA DAC, BGR palette and the last valid entry.
    mov ax,0x4f08
    mov bx,0x0800
    int 0x10
    cmp ax,0x014f
    jne failed
    mov ax,0x4f08
    mov bl,1
    int 0x10
    cmp bh,6
    jne failed
    push di
    mov di,buffer+256
    mov dword [di],0x00331122
    mov ax,0x4f09
    mov bx,0x80
    mov cx,1
    mov dx,255
    int 0x10
    cmp ax,0x004f
    jne failed
    mov ax,0x4f09
    inc cx
    xor bx,bx
    int 0x10
    cmp ax,0x014f
    jne failed
    mov dword [di],-1
    mov ax,0x4f09
    mov bl,1
    dec cx
    int 0x10
    cmp ax,0x004f
    jne failed
    cmp dword [di],0x00331122
    jne failed
    pop di
    mov ax,0x4f02
    mov bx,0xc101
    int 0x10
    cmp ax,0x4f
    jne failed
    ; The preserve flag must retain both banks when changing access.
    mov ax,0x4f02
    mov bx,0x8101
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f05
    xor bx,bx
    mov dx,255
    int 0x10
    push es
    push word 0xa000
    pop es
    cmp byte [es:0xffff],0x74
    jne failed
    pop es
    mov ax,0x4f04
    mov cx,15
    xor dx,dx
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp bx,64
    ja failed
    mov bx,0x5000
    mov dl,1
    mov ax,0x4f04
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f05
    xor bx,bx
    xor dx,dx
    int 0x10
    mov ax,0x4f04
    mov bx,0x5000
    mov cx,15
    mov dl,2
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f05
    mov bx,0x100
    int 0x10
    cmp dx,255
    jne failed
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
    cmp word [di],0x9b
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
    mov ax,0x4f0b
    xor bx,bx
    mov dx,0x141
    mov ecx,40000000
    int 0x10
    cmp ax,0x4f
    jne failed
    cmp ecx,40000000
    jne failed
    push di
    mov di,crtc
    mov bx,0x4941
    mov ax,0x4f02
    int 0x10
    pop di
    cmp ax,0x4f
    jne failed
    ; Stereo is not advertised. Unsupported operations must not flip.
    mov ax,0x4f07
    mov bx,3
    int 0x10
    cmp ax,0x014f
    jne failed
    mov ax,0x4f07
    mov bx,0x82
    mov ecx,800*600*4
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f07
    mov bx,4
    int 0x10
    test cx,cx
    jz failed
    mov ax,0x4f07
    mov bx,1
    int 0x10
    cmp dx,600
    jne failed
    xor bx,bx
    xor cx,cx
    xor dx,dx
    mov ax,0x4f07
    int 0x10
    cmp ax,0x4f
    jne failed
    mov ax,0x4f06
    mov bx,3
    int 0x10
    cmp bx,27960
    jne failed
    mov ax,0x4f06
    mov bx,2
    mov cx,3201
    int 0x10
    cmp cx,801
    jne failed
    mov ax,0x4f06
    xor bx,bx
    mov cx,65535
    int 0x10
    cmp ax,0x024f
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
    ; Reject the tail before restoring any part of the previous mode.
    mov dword [save+12],-1
    mov ax,0x4f04
    mov bx,save
    mov dl,2
    int 0x10
    cmp ax,0x014f
    jne failed
    mov ax,0x4f03
    int 0x10
    cmp bx,0x4142
    jne failed
    mov dword [save+12],832*600+32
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
    ; Copy the complete ROM to writable conventional RAM for PMID.
    mov ax,0x4f0a
    xor bx,bx
    int 0x10
    cmp ax,0x4f
    jne failed
    mov [compat],di
    push ds
    push es
    pop ds
    push cs
    pop es
    xor si,si
    mov di,rom
    mov cx,4096
    cld
    rep movsw
    pop ds
    mov si,rom
.search:
    cmp dword [si],'PMID'
    je .found
    inc si
    cmp si,rom+8192-20
    jb .search
    jmp failed
.found:
    mov ax,[si+4]
    mov [pmcall],ax
    mov ax,[si+6]
    mov [pminit],ax
    mov word [si+16],32
    mov byte [si+18],1
    xor eax,eax
    mov ax,cs
    shl eax,4
    add eax,rom
    mov [code16+2],ax
    mov [alias+2],ax
    shr eax,16
    mov [code16+4],al
    mov [alias+4],al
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
    mov esi,eax
    mov eax,cr0
    or al,1
    mov cr0,eax
    jmp dword far [entry]
entry dd 0
    dw 8
align 8
gdt:
    dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff
code16 dq 0x00009a0000001fff
alias dq 0x0000920000001fff
gdtr:
    dw 39
    dd 0
bits 32
flat:
    mov ax,16
    mov ds,ax
    mov es,ax
    cld
    mov ebp,esi
    sub ebp,flat
    ; PMID uses a 16-bit stack below the caller's data buffer.
    mov ax,32
    mov ss,ax
    mov esp,0x1e00
    call word far [ds:ebp+pminit]
    ; Use a real 16-bit data selector for ES:DI in the relocated entry.
    push es
    push edi
    mov ax,32
    mov es,ax
    mov di,0x1e00
    mov ax,0x4f00
    call word far [ds:ebp+pmcall]
    cmp ax,0x4f
    jne idle
    cmp word [es:di+16],32
    jne idle
    mov di,[es:di+14]
    cmp word [es:di],0x101
    jne idle
    movzx esi,word [ds:ebp+compat]
    lea esi,[esi+ebp+rom]
    mov bx,0x1e00
    mov cx,8
    mov dl,1
    mov ax,0x4f04
    call word far [ds:ebp+pmcall]
    cmp ax,0x4f
    jne idle
    mov bx,0x8101
    mov ax,0x4f02
    call word far [ds:ebp+pmcall]
    cmp ax,0x4f
    jne idle
    ; Set a window through the compatibility table and observe its LFB alias.
    movzx eax,word [esi]
    add eax,esi
    xor ebx,ebx
    mov edx,2
    call eax
    cmp ax,0x4f
    jne idle
    mov byte [0xa0000],0x37
    mov edi,[ds:ebp+buffer+40]
    cmp byte [edi+0x20000],0x37
    jne idle
    movzx eax,word [esi+4]
    add eax,esi
    mov edi,0x1e40
    mov dword [es:edi],0x331122
    mov ecx,1
    mov edx,31
    call eax
    cmp ax,0x4f
    jne idle
    mov al,31
    mov dx,0x3c7
    out dx,al
    add dl,2
    in al,dx
    cmp al,0x33
    jne idle
    mov bx,0x1e00
    mov cx,8
    mov dl,2
    mov ax,0x4f04
    call word far [ds:ebp+pmcall]
    cmp ax,0x4f
    jne idle
    pop edi
    pop es
    mov ax,16
    mov ss,ax
    lea esp,[ebp+0xf000]
    mov ax,0x4f03
    call word far [ebp+pmcall]
    cmp ax,0x4f
    jne idle
    cmp bx,0x4141
    jne idle
    movzx eax,word [esi+2]
    add eax,esi
    mov ecx,832*600+32
    mov edx,ecx
    shr edx,16
    xor ebx,ebx
    call eax
    cmp ax,0x4f
    jne idle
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
crtc dw 1056,840,968,628,601,605
    db 0
    dd 40000000
    dw 6032
    times 40 db 0
compat dw 0
pmcall dw 0,24
pminit dw 0,24
save equ 0x1000
buffer equ 0x1100
rom equ 0x2000
