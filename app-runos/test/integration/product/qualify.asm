; Run from G.COM on the disposable DOS 5 clone only.
bits 16
org 100h
    cld
    mov al,0a1h
    out 80h,al
    mov eax,1
    mov ecx,1048576
integer:
    imul eax,eax,1664525
    add eax,1013904223
    dec ecx
    jnz integer
    cmp eax,86900001h
    jne fail
    mov di,buffer
    mov cx,16384
    xor al,al
fill:
    stosb
    inc al
    loop fill
    mov al,0a2h
    out 80h,al
    mov bp,1
    call sum
    mov al,0a3h
    out 80h,al
    mov bp,4051
    call sum
    mov al,0a4h
    out 80h,al
    mov dx,1f7h
    mov cx,4096
poll:
    in al,dx
    loop poll
    mov al,0a5h
    out 80h,al
    mov di,scratch
    mov cx,4096
    rep insb
    ; POST port is unused by the guest once DOS has booted.
    mov dx,80h
    mov si,scratch
    mov cx,4096
    rep outsb
    mov al,0a6h
    out 80h,al

    ; DOS create-new, never truncate an existing file.
    mov ah,5bh
    xor cx,cx
    mov dx,name
    int 21h
    jc fail
    mov bx,ax
    mov ah,40h
    mov cx,16384
    mov dx,buffer
    int 21h
    jc fail
    cmp ax,16384
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov ax,3d00h
    mov dx,name
    int 21h
    jc fail
    mov bx,ax
    mov ah,3fh
    mov cx,16384
    mov dx,scratch
    int 21h
    jc fail
    cmp ax,16384
    jne fail
    mov ah,3eh
    int 21h
    jc fail
    mov si,buffer
    mov di,scratch
    mov cx,16384
    repe cmpsb
    jne fail
    mov al,0a7h
    out 80h,al
    sti
    hlt
    mov dx,busy
    mov ah,9
    int 21h
spin:
    mov ah,1
    int 16h
    jz spin
    xor ah,ah
    int 16h
    cmp al,'a'
    jne fail
    mov dx,masked
    mov ah,9
    int 21h
    cli
    mov word [nmis],0
    xor ax,ax
    mov es,ax
    mov word [es:8],nmi
    mov [es:10],cs
    mov al,0a8h
    out 80h,al
    hlt
    ; Only an instrumented run explicitly requests this event.
    cmp word [nmis],1
    jne fail
    mov al,0a9h
    out 80h,al
    hlt
nmi:
    inc word [cs:nmis]
    iret
sum:
    mov ecx,1048576
    xor eax,eax
    xor bx,bx
next:
    movzx edx,byte [buffer+bx]
    add eax,edx
    add bx,bp
    and bx,16383
    dec ecx
    jnz next
    cmp eax,133693440
    jne fail
    ret
fail:
    sti
    mov dx,bad
    mov ah,9
    int 21h
    int 20h
busy db 'CHECKED BUSY',13,10,'$'
masked db 'MASKED HLT',13,10,'$'
bad db 'CHECK FAILED',13,10,'$'
name db 'RUNOS7.BIN',0
nmis dw 0
buffer equ 1000h
scratch equ 5000h
