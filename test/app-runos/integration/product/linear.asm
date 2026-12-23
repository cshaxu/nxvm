bits 16
org 100h

; Use the actual BIOS allocations. Enter flat data addressing for the
; pixel writes. The host test ends this disposable program with a space key.
    mov ax,0x2401
    int 0x15
    mov di,buffer
    mov dword [di],'VBE2'
    mov ax,0x4f00
    call vbe
    cmp dword [di],'VESA'
    jne failed
    mov ax,0x4f15
    mov bx,1
    xor cx,cx
    xor dx,dx
    call vbe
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
    call vbe
    push es
    push word 0xa000
    pop es
    mov byte [es:0],0x61
    mov byte [es:0xffff],0x29
    mov ax,0x4f05
    xor bx,bx
    mov dx,255
    call vbe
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
    call vbe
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
    call vbe
    cmp dword [di],0x00331122
    jne failed
    pop di
    mov ax,0x4f02
    mov bx,0xc101
    call vbe
    ; The preserve flag must retain both banks when changing access.
    mov ax,0x4f02
    mov bx,0x8101
    call vbe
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
    call vbe
    cmp bx,64
    ja failed
    mov bx,0x5000
    mov dl,1
    mov ax,0x4f04
    call vbe
    mov ax,0x4f05
    xor bx,bx
    xor dx,dx
    int 0x10
    mov ax,0x4f04
    mov bx,0x5000
    mov cx,15
    mov dl,2
    call vbe
    mov ax,0x4f05
    mov bx,0x100
    int 0x10
    cmp dx,255
    jne failed
    ; Exercise both access methods for every advertised geometry.
    mov si,modes
    mov bp,13
.next:
    lodsw
    mov cx,ax
    mov ax,0x4f01
    call vbe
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
    ; Each banked and linear page must fit in the same 16 MiB.
    cmp byte [di+2],7
    jne failed
    cmp dword [di+4],(64<<16)|64
    jne failed
    cmp word [di+8],0xa000
    jne failed
    cmp dword [di+62],150000000
    jne failed
    movzx ebx,word [di+20]
    movzx eax,ax
    imul ebx,eax
    mov eax,0x1000000
    xor edx,edx
    div ebx
    dec ax
    cmp al,[di+29]
    jne failed
    cmp al,[di+52]
    jne failed
    cmp al,[di+53]
    jne failed
    mov bx,cx
    or bx,0x8000
    mov ax,0x4f02
    call vbe
    mov ax,0x4f03
    call vbe
    cmp bx,cx
    jne failed
    cmp dword [di+12],0
    je failed
    mov ax,0x4f05
    xor bx,bx
    mov dx,1
    call far [di+12]
    cmp ax,0x4f
    jne failed
    mov ax,0x4f05
    mov bh,1
    xor dx,dx
    call far [di+12]
    cmp ax,0x4f
    jne failed
    cmp dx,1
    jne failed
    or cx,0x4000
    mov bx,cx
    mov ax,0x4f02
    call vbe
    mov ax,0x4f03
    int 0x10
    cmp bx,cx
    jne failed
    mov ax,0x4f05
    xor bx,bx
    int 0x10
    cmp ax,0x034f
    jne failed
    mov ax,0x4f06
    mov bl,1
    call vbe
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
    call vbe
    mov dword [di],0
    mov bl,1
    mov ax,0x4f09
    int 0x10
    cmp dword [di],0x00112233
    jne failed
    mov ax,0x4f01
    mov cx,0x141
    call vbe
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
    call vbe
    mov ax,0x4f03
    int 0x10
    cmp bx,0x4141
    jne failed
    ; Re-enter the linear surface from text and planar Setup-style VGA.
    mov si,legacy_modes
.handoff:
    lodsw
    mov bp,ax
    int 0x10
    mov ax,0x4f03
    call vbe
    cmp bx,bp
    jne failed
    mov ax,0x4f02
    mov bx,0x4141
    call vbe
    mov ax,0x4f03
    call vbe
    cmp bx,0x4141
    jne failed
    cmp si,legacy_end
    jb .handoff
    mov ax,0x4f0b
    xor bx,bx
    mov dx,0x141
    xor ecx,ecx
    call vbe
    cmp ecx,10000000
    jne failed
    mov ax,0x4f0b
    mov ecx,-1
    call vbe
    cmp ecx,150000000
    jne failed
    mov ax,0x4f0b
    mov ecx,40000000
    call vbe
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
    call vbe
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
    ; A non-pixel offset must not disturb either the active or queued page.
    mov bx,2
    mov ecx,1
    mov ax,0x4f07
    int 0x10
    cmp ax,0x014f
    jne failed
    call check_flip
    cmp dx,600
    jne failed
    ; Schedule a return to the first page without waiting in the BIOS.
    mov bx,2
    xor ecx,ecx
    mov ax,0x4f07
    call vbe
    call check_flip
    test dx,dx
    jnz failed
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
    call vbe
    cmp bx,3328
    jne failed
    mov ax,0x4f07
    xor bx,bx
    mov cx,32
    mov dx,600
    call vbe
    mov ax,0x4f04
    mov cx,8
    xor dx,dx
    int 0x10
    cmp bx,1
    jne failed
    mov ax,0x4f04
    mov bx,save
    mov dl,1
    call vbe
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
    call vbe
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
    call vbe
    cmp cx,0x1000
    ja failed
    push ds
    push es
    pop ds
    push cs
    pop es
    ; The 4F0A block must remain callable outside the copied BIOS image.
    mov si,di
    mov di,compat
    cld
    rep movsb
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
    xor ax,ax
    mov bx,si
    mov cx,20
.checksum:
    add al,[bx]
    inc bx
    loop .checksum
    test al,al
    jnz failed
    mov ax,[si+4]
    mov [pmcall],ax
    mov ax,[si+6]
    mov [pminit],ax
    mov word [si+8],40
    mov word [si+10],48
    mov word [si+12],56
    mov word [si+14],64
    mov word [si+16],32
    mov byte [si+18],1
    xor eax,eax
    mov ax,cs
    shl eax,4
    lea edx,[eax+0x6000]
    mov [bda+2],dx
    shr edx,16
    mov [bda+4],dl
    mov di,0x6000
    mov cx,0x300
    push eax
    xor ax,ax
    rep stosw
    pop eax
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
check_flip:
    mov bp,0xffff
.pending:
    mov ax,0x4f07
    mov bx,4
    call vbe
    test cx,cx
    jnz .complete
    dec bp
    jnz .pending
    jmp failed
.complete:
    mov ax,0x4f07
    mov bx,1
    call vbe
    test cx,cx
    jnz failed
    ret
vbe:
    int 0x10
    cmp ax,0x4f
    jne failed
    ret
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
bda dq 0x00009200000005ff
    dq 0x0000920a0000ffff,0x0000920b0000ffff,0x0000920b80007fff
gdtr:
    dw gdtr-gdt-1
    dd 0
bits 32
%macro invoke 1
    mov ax,%1
    call word far [ds:ebp+pmcall]
    cmp ax,0x4f
    jne idle
%endmacro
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
    invoke 0x4f00
    cmp word [es:di+16],32
    jne idle
    mov di,[es:di+14]
    cmp word [es:di],0x101
    jne idle
    mov di,0x1e00
    mov cx,0x141
    invoke 0x4f01
    cmp dword [es:di+12],0
    jne idle
    mov eax,[ds:ebp+buffer+40]
    cmp [es:di+40],eax
    jne idle
    mov bx,1
    invoke 0x4f06
    cmp bx,3328
    jne idle
    lea esi,[ebp+compat]
    mov bx,0x1e00
    mov cx,8
    mov dl,1
    invoke 0x4f04
    mov bx,0x8101
    invoke 0x4f02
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
    mov bx,1
    mov dx,31
    mov dword [es:edi],0
    invoke 0x4f09
    cmp dword [es:edi],0x331122
    jne idle
    mov bx,0x1e00
    mov cx,8
    mov dl,2
    invoke 0x4f04
    invoke 0x4f03
    cmp bx,0x4141
    jne idle
    xor bx,bx
    xor cx,cx
    xor dx,dx
    invoke 0x4f07
    movzx eax,word [esi+2]
    add eax,esi
    mov ecx,832*600+32
    mov edx,ecx
    shr edx,16
    mov ebx,0x80
    call eax
    cmp ax,0x4f
    jne idle
    mov bx,1
    invoke 0x4f07
    cmp cx,32
    jne idle
    cmp dx,600
    jne idle
    pop edi
    pop es
    mov ax,16
    mov ss,ax
    lea esp,[ebp+0xf000]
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

legacy_modes dw 3,0x12,3
legacy_end:
modes dw 0x111,0x114,0x117,0x11a,0x140,0x141,0x142,0x143,0x144,0x101,0x103,0x105,0x107
crtc dw 1056,840,968,628,601,605
    db 0
    dd 40000000
    dw 6032
    times 40 db 0
compat equ 0x4000
pmcall dw 0,24
pminit dw 0,24
save equ 0x1000
buffer equ 0x1100
rom equ 0x2000
%if ($-$$) > (save-100h)
    %error "COM overlaps VBE scratch buffers"
%endif
