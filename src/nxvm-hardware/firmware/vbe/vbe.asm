bits 16
org 0
    dw 0xaa55
    db 16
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
    cmp eax,PCI_ID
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
%macro pci_access 4
%1:
    push edx
    push ebx
    movzx ebx,al
    or ebx,PCI_SELECTOR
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

%2:
    mov al,4
    call %1
    and al,3
    cmp al,3
    jne .bad
    mov al,0x14
    call %1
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

%3:
    mov al,0x18
    call %1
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

; Read the backed length, not the rounded BAR size. DX retains BAR2.
%4:
    call %3
    jc .done
    add dx,16
    in eax,dx
    sub dx,16
.done:
    ret

%endmacro
pci_access pci_read,port,extension,capacity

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
%if VIEWPORT
    cmp al,0xf0
    je register_mode
%endif
    cmp al,0
    je info
    cmp al,1
    je describe
    cmp al,2
    je select_mode
    cmp al,3
    je current
    cmp al,0x0a
    je pm_table
    cmp al,0x0b
    je pixel_clock
    cmp al,5
    je bank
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

; Real-mode WinFuncPtr has the INT 10h register contract and a far return.
bank_call:
    pushf
    push cs
    call bank
    retf

; Verify that the chip accepted the one-based window selector.
%macro select_bank 1
    lea eax,[edi+1]
    out dx,eax
    in eax,dx
    dec eax
    cmp eax,edi
    jne %1
%endmacro

bank:
    pushad
    mov bp,sp
    movzx edi,dx
    call port
    jc invalid
    call extension
    jc invalid
    in eax,dx
    test eax,eax
    jz .unavailable
    dec ax
    cmp bx,0x100
    je .get
    test bx,bx
    jnz invalid
    select_bank invalid
    popad
    jmp ok
.get:
    mov [ss:bp+20],ax
    popad
    jmp ok
.unavailable:
    popad
    mov ax,0x034f
    iret

; Register-only transport for NT5 VideoPort without ES:DI services.
%if VIEWPORT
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

%endif
info:
    pushad
    call capacity
    jc invalid
    shr eax,16
    mov bx,ax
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
    ; Protected callers supply a data selector for the relocated ROM.
    mov ax,cs
    cmp byte [cs:pm_info+18],1
    jne .pointers
    mov ax,[cs:pm_info+16]
.pointers:
    mov word [es:di+6],oem_name
    mov [es:di+8],ax
    mov word [es:di+14],numbers
    mov [es:di+16],ax
    mov [es:di+18],bx
    mov word [es:di+20],0x0300
    mov word [es:di+22],brand
    mov [es:di+24],ax
    mov word [es:di+26],product
    mov [es:di+28],ax
    mov word [es:di+30],revision
    mov [es:di+32],ax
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
    mov word [es:di],0x009b
    mov byte [es:di+2],7
    mov word [es:di+4],64
    mov word [es:di+6],64
    mov word [es:di+8],0xa000
    cmp byte [cs:pm_info+18],1
    je .layout
    mov word [es:di+12],bank_call
    mov [es:di+14],cs
.layout:
    mov byte [es:di+26],1
    mov dword [es:di+62],150000000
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
    call capacity
    jc invalid
    xor edx,edx
    div ecx
    dec ax
    ; All three page counts are bytes even when many more pages fit.
    cmp ax,255
    jbe .pages
    mov al,255
.pages:
    mov [es:di+29],al
    mov [es:di+52],al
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

pixel_clock:
    test bl,bl
    jnz fail
    pushad
    mov bx,dx
    call lookup
    popad
    jc fail
    cmp ecx,10000000
    jae .upper
    mov ecx,10000000
.upper:
    cmp ecx,150000000
    jbe ok
    mov ecx,150000000
    jmp ok

; Progressive digital scanout. Validate both blanking intervals before
; programming anything. Derive the period from the clock, not the hint.
period:
    pushad
    mov bp,sp
    test byte [es:di+12],0xf3
    jnz .bad
    mov ebx,eax
    and ax,4095
    shr ebx,12
    and bx,4095
    call .axis
    jc .bad
    add di,6
    mov ax,bx
    call .axis
    jc .bad
    mov ecx,[es:di+7]
    cmp ecx,10000000
    jb .bad
    cmp ecx,150000000
    ja .bad
    movzx eax,word [es:di-6]
    movzx edx,word [es:di]
    imul eax,edx
    mov edx,1000000000
    mul edx
    cmp edx,ecx
    jae .bad
    div ecx
    cmp eax,10000000
    jb .bad
    cmp eax,40000000
    ja .bad
    mov [ss:bp+8],eax
    popad
    clc
    ret
.bad:
    popad
    stc
    ret
.axis:
    cmp ax,[es:di+2]
    ja .reject
    mov ax,[es:di+2]
    cmp ax,[es:di+4]
    jae .reject
    mov ax,[es:di+4]
    cmp ax,[es:di]
    ja .reject
    clc
    ret
.reject:
    stc
    ret

select_mode:
    cmp bx,0x80
    jae .extended
    xor ah,ah
    mov al,bl
    int 0x10
    jmp ok
.extended:
    pushad
    call extension
    jc invalid
    call port
    jc invalid
    test bx,0x3600
    jnz invalid
    mov cx,bx
    and bx,0x1ff
    call lookup
    jc invalid
    test cx,0x0800
    jz .standard
    call period
    jc invalid
.standard:
    test cx,0x8000
    jnz .set
    bts eax,31
.set:
    out dx,eax
    btr eax,31
    mov ebx,eax
    in eax,dx
    cmp eax,ebx
    jne invalid
    test cx,0x4000
    jnz .linear
    call extension
    mov eax,1
    out dx,eax
.linear:
    test cx,0x0800
    jz .complete
    call extension
    add dx,4
    mov eax,ebp
    out dx,eax
.complete:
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
    call extension
    in eax,dx
    test eax,eax
    jnz .done
    or bx,0x4000
    jmp .done
.legacy:
    cmp byte [cs:pm_info+18],1
    je .unavailable
    mov ah,0x0f
    int 0x10
    movzx bx,al
.done:
    pop si
    pop dx
    pop eax
    jmp ok
.unavailable:
    pop si
    pop dx
    pop eax
    jmp fail
pitch:
    pushad
    mov bp,sp
    call capacity
    jc invalid
    mov edi,eax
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
    mov ecx,eax
    out dx,eax
    in eax,dx
    cmp ecx,eax
    je .result
    popad
    mov ax,0x024f
    iret
.read:
    in eax,dx
    jmp .result
.max:
    shr eax,12
    and eax,4095
    mov ecx,eax
    mov eax,edi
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
    mov eax,edi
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
    cmp bx,4
    je .status
    shr eax,27
    mov [ss:bp+12],eax
    add dx,4
    in eax,dx
    mov esi,eax
    add dx,4
    cmp bx,1
    je .get
    mov ax,bx
    and ax,0xff7f
    cmp ax,2
    je .bytes
    test ax,ax
    jnz invalid
    movzx ecx,cx
    cmp ecx,esi
    jae invalid
    mov eax,esi
    imul eax,edi
    add eax,ecx
    jc invalid
    mov ecx,eax
    test bl,bl
    jnz .queue
    out dx,eax
    in eax,dx
    cmp eax,ecx
    jne invalid
    jmp .done
.bytes:
    mov eax,ecx
    xor edx,edx
    div dword [ss:bp+12]
    test edx,edx
    jnz invalid
    mov ecx,eax
.queue:
    call capacity
    jc invalid
    add dx,8
    cmp ecx,eax
    jae invalid
    mov eax,ecx
    out dx,eax
    in eax,dx
    inc ecx
    cmp eax,ecx
    jne .check
    test bl,0x80
    jz .done
    call wait_frame
    jc invalid
.check:
    call port
    add dx,8
    in eax,dx
    dec ecx
    cmp eax,ecx
    jne invalid
.done:
    popad
    jmp ok
.status:
    call extension
    jc invalid
    add dx,8
    in eax,dx
    test eax,eax
    mov word [ss:bp+24],0
    setz [ss:bp+24]
    popad
    jmp ok
.get:
    in eax,dx
    xor edx,edx
    div esi
    cmp eax,65535
    ja invalid
    mov [ss:bp+24],dx
    mov [ss:bp+20],ax
    jmp .done

%macro frame_wait 2
%1:
    pushad
    call %2
    jc .end
    add dx,12
    in eax,dx
    mov ebx,eax
    mov ecx,0xffff
.wait:
    in eax,dx
    cmp eax,ebx
    jne .ready
    loop .wait
    stc
    jmp .end
.ready:
    clc
.end:
    popad
    ret

%endmacro
frame_wait wait_frame,extension

; Reserve the first block for the extension. Standard VGA 1Ch owns
; sequencer/CRTC, BIOS data and DAC state. Never program a partial
; extension when a saved pitch, origin, bank or timing is invalid.
state:
    test cx,cx
    jz fail
    test cx,0xfff0
    jnz fail
    cmp dl,2
    ja fail
    test dl,dl
    jnz .transfer
    push cx
    and cx,7
    mov bx,0
    jz .size
    mov ax,0x1c00
    int 0x10
    cmp al,0x1c
    jne .error
.size:
    pop cx
    test cl,8
    jz ok
    inc bx
    jmp ok
.error:
    pop cx
    jmp fail
.transfer:
    pushad
    mov bp,sp
    test cl,8
    jz .legacy
    cmp dl,1
    jne .restore
    call port
    jc invalid
    mov dword [es:bx],'RVST'
    in eax,dx
    mov [es:bx+4],eax
    add dx,4
    in eax,dx
    mov [es:bx+8],eax
    add dx,4
    in eax,dx
    mov [es:bx+12],eax
    call extension
    jc invalid
    in eax,dx
    mov [es:bx+16],eax
    add dx,4
    in eax,dx
    mov [es:bx+20],eax
    add bx,64
    mov dl,1
    jmp .legacy
.restore:
    cmp dword [es:bx],'RVST'
    jne invalid
    call port
    jc invalid
    mov eax,[es:bx+20]
    sub eax,10000000
    cmp eax,30000000
    ja invalid
    call capacity
    jc invalid
    shr eax,16
    cmp [es:bx+16],eax
    ja invalid
    add dx,16
    mov eax,[es:bx+4]
    out dx,eax
    add dx,4
    mov eax,[es:bx+8]
    out dx,eax
    add dx,4
    mov eax,[es:bx+12]
    out dx,eax
    add dx,4
    in eax,dx
    test eax,eax
    jz invalid
    cmp dword [es:bx+4],0
    jne .valid
    cmp dword [es:bx+16],0
    jne invalid
.valid:
    add bx,64
    mov dl,2
.legacy:
    and cx,7
    jz .commit
    mov ah,0x1c
    mov al,dl
    int 0x10
    cmp al,0x1c
    jne invalid
.commit:
    test byte [ss:bp+24],8
    jz .done
    cmp byte [ss:bp+20],2
    jne .done
    mov bx,[ss:bp+16]
    call port
    add bx,4
    mov cx,3
.next:
    mov eax,[es:bx]
    out dx,eax
    add dx,4
    add bx,4
    loop .next
    call extension
    mov eax,[es:bx]
    out dx,eax
    add dx,4
    mov eax,[es:bx+4]
    out dx,eax
.done:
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
    cmp bl,0x80
    jne .regular
    call wait_frame
    jc invalid
    xor bl,bl
.regular:
    cmp bl,1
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
%if VIEWPORT
    ; Select the largest complete timing fitting the host client area.
    call port
    jc .default
    add dx,12
    in eax,dx
    and eax,0x3fffffff ; strip live viewport and interrupt flags
    jnz .fit
.default:
%endif
    mov eax,PREFERRED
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

oem_name db OEM_NAME,0
brand db BRAND,0
product db PRODUCT,0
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
%if %2 > MAX_WIDTH || %3 > MAX_HEIGHT || (%2 * %3 * (%4 / 8)) > MIN_VRAM_BYTES
    %error Invalid SVGA mode geometry
%endif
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
; 16-bit protected-mode entry. The caller supplies a writable alias of
; this image and a 16-bit stack. No real-mode vector chaining in PM.
pm_info:
    db 'PMID'
    dw pm_entry,pm_init,0,0xa000,0xb000,0xb800,0xc000
    db 0
%define byte_sum(x) (((x) & 255) + ((x) >> 8))
    db (-(80+77+73+68+0xa0+0xb0+0xb8+0xc0+byte_sum(pm_entry-$$)+byte_sum(pm_init-$$))) & 255
pm_init:
    retf
pm_entry:
    cmp byte [cs:pm_info+18],1
    jne .bad
    cmp ah,0x4f
    jne .bad
    cmp al,2
    jne .check_state
    cmp bx,0x80
    jb .bad
.check_state:
    cmp al,4
    jne .call
    cmp cx,8
    jne .bad
.call:
    pushf
    push cs
    call service
    retf
.bad:
    mov ax,0x014f
    retf

pm_table:
    test bl,bl
    jnz fail
    push cs
    pop es
    mov di,pm32
    mov cx,pm_end-pm32
    jmp ok

; VBE 2 interface. Relative calls only, copied independently of the ROM.
bits 32
pm32:
    dw .window-pm32,.start-pm32,.palette-pm32,0
.window:
    pushad
    test bx,bx
    jnz .bad
    movzx edi,dx
    call pm_port
    jc .bad
    call pm_extension
    jc .bad
    in eax,dx
    test eax,eax
    jz .unavailable
    select_bank .bad
    jmp .ok
.unavailable:
    popad
    mov ax,0x034f
    ret
.start:
    pushad
    movzx edi,dx
    shl edi,16
    mov di,cx
    call pm_capacity
    jc .bad
    shr eax,2
    cmp edi,eax
    jae .bad
    call pm_port
    jc .bad
    in eax,dx
    shr eax,27
    jz .bad
    mov ecx,eax
    mov esi,edx
    lea eax,[edi*4]
    xor edx,edx
    div ecx
    mov edx,esi
    add dx,8
    mov edi,eax
    test bx,bx
    jz .now
    cmp bx,0x80
    jne .bad
    call pm_extension
    jc .bad
    add dx,8
    mov eax,edi
    out dx,eax
    call pm_wait
    jc .bad
    lea edx,[esi+8]
    jmp .verify
.now:
    out dx,eax
.verify:
    in eax,dx
    cmp eax,edi
    jne .bad
    jmp .ok
.palette:
    pushad
    movzx ecx,cx
    movzx edx,dx
    lea eax,[ecx+edx]
    cmp eax,256
    ja .bad
    test bl,bl
    jz .set
    cmp bl,0x80
    jne .bad
    call pm_wait
    jc .bad
.set:
    jecxz .ok
    mov al,dl
    mov dx,0x3c8
    out dx,al
    inc dx
.next:
    mov al,[es:edi+2]
    out dx,al
    mov al,[es:edi+1]
    out dx,al
    mov al,[es:edi]
    out dx,al
    add edi,4
    loop .next
.ok:
    popad
    mov ax,0x004f
    ret
.bad:
    popad
    mov ax,0x014f
    ret

    pci_access pm_pci,pm_port,pm_extension,pm_capacity
    frame_wait pm_wait,pm_extension
pm_end:
bits 16
    times 8192-($-$$) db 0
