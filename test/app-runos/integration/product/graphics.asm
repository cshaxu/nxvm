; DOS 5 COM probe. Read real controller packets with IRQ delivery masked,
; then present three bands only after motion, left press and release.
bits 16
org 100h
    cli
    mov al,60h
    out 64h,al
    mov al,44h
    out 60h,al
    mov al,0d4h
    out 64h,al
    mov al,0f4h
    out 60h,al
    call aux
    cmp al,0fah
    jne failed
    mov si,ready
    call print
motion:
    call packet
    or ax,ax
    jz motion
    mov si,moved
    call print
press:
    call packet
    test bl,1
    jz press
    mov si,pressed
    call print
release:
    call packet
    test bl,1
    jnz release
    mov al,0d4h
    out 64h,al
    mov al,0f5h
    out 60h,al
    call aux
    cmp al,0fah
    jne failed
    mov al,60h
    out 64h,al
    mov al,45h
    out 60h,al
    sti
    mov ax,13h
    int 10h
    push word 0a000h
    pop es
    xor di,di
    cld
    mov al,4
    mov cx,320*64
    rep stosb
    mov al,2
    mov cx,320*72
    rep stosb
    mov al,1
    mov cx,320*64
    rep stosb
    xor ah,ah
    int 16h
    mov ax,3
    int 10h
    mov dx,done
    mov ah,9
    int 21h
    int 20h
failed:
    sti
    mov ax,4c01h
    int 21h

packet:
    call aux
    mov bl,al
    call aux
    mov ah,al
aux:
    in al,64h
    test al,1
    jz aux
    test al,20h
    in al,60h
    jz aux
    ret
print:
    lodsb
    test al,al
    jz .end
    mov ah,0eh
    xor bx,bx
    int 10h
    jmp print
.end:
    ret
ready db 'AUX READY ',0
moved db 'MOVED ',0
pressed db 'DOWN ',0
done db 'AUX RELEASED',13,10,'$'
