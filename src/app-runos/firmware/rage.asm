bits 16
org 0
    dw 0xaa55
    db 4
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
    cmp eax,0x47491002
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
    cmp ah,0xa0
    je ati
    popf
    jmp far [cs:chain]
ati:
    popf
    cmp al,2
    je set_mode
    cmp al,5
    je aperture
    cmp al,8
    je size_query
    cmp al,9
    je device
    mov ah,2
    iret
; Extended mode via caller CRTC table (AH=A0, AL=02, CH=81).
; CRTC H/V total+display, sync, start/pitch and control at PCI BAR1.
set_mode:
    cmp ch,0x81
    jne .unsupported
    pushad
    push ds
    mov ds,dx
    mov si,bx
    mov al,4
    call pci_read
    and al,3
    cmp al,3
    jne .fail
    mov al,0x14
    call pci_read
    and eax,0xffffff00
    cmp eax,0xc000
    jb .fail
    cmp eax,0xcf00
    ja .fail
    mov dx,ax
    mov al,cl
    and al,0xc0
    cmp al,0x80
    jne .fail
    and cl,0xf
    cmp cl,2
    jb .fail
    cmp cl,5
    je .fail
    cmp cl,6
    ja .fail
    movzx ebx,byte [si+7]
    inc bx
    cmp bx,160
    ja .fail
    cmp word [si+12],1023
    ja .fail
    shl ebx,22
    movzx eax,byte [si+7]
    shl eax,16
    mov al,[si+6]
    out dx,eax
    add dx,4
    movzx eax,byte [si+9]
    shl eax,16
    mov al,[si+8]
    out dx,eax
    add dx,4
    movzx eax,word [si+12]
    shl eax,16
    mov ax,[si+10]
    out dx,eax
    add dx,4
    movzx eax,byte [si+16]
    shl eax,16
    mov ax,[si+14]
    out dx,eax
    add dx,8
    mov eax,ebx
    out dx,eax
    add dx,8
    mov eax,0x03000000
    mov ah,cl
    out dx,eax
    in eax,dx
    cmp ah,cl
    jne .fail
    pop ds
    popad
    xor ah,ah
    iret
.fail:
    pop ds
    popad
.unsupported:
    mov ah,2
    iret
; PCI controls the aperture. Do not relocate it with a legacy GX call.
aperture:
    test cl,0xfa
    jnz .bad
    push eax
    mov al,4
    call pci_read
    test al,2
    pop eax
    jz .bad
    xor ah,ah
    iret
.bad:
    mov ah,1
    iret
size_query:
    mov cx,32
    xor ah,ah
    iret
device:
    pushad
    push ds
    push es
    push cs
    pop ds
    mov es,dx
    mov di,bx
    mov si,header
    mov cx,16
    cld
    rep movsw
    mov al,0x10
    call pci_read
    shr eax,20
    mov [es:bx+16],ax
    mov al,0x14
    call pci_read
    and ax,0xff00
    mov [es:bx+24],ax
    pop es
    pop ds
    popad
    xor ah,ah
    iret
; ATI query header, no EEPROM modes. Base addresses come from live BARs.
header:
    dw 32
    db 1,0
    dw 32
    db 36,1
    dw 0x475c
    db 0,5,0,0x14,7,0
    dw 0
    db 2,0x43,0,1
    times 32-($-header) db 0
    times 2048-($-$$) db 0
