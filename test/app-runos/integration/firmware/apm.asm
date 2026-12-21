; Check firmware PCI configuration, then request power-off via the APM BIOS.
bits 16
org 7c00h
cli
xor ax,ax
mov ss,ax
mov sp,7c00h
sti
mov dx,0cf8h
mov eax,80002040h
out dx,eax
mov dx,0cfch
in eax,dx
cmp eax,601h
jne fail
mov dx,0cf8h
mov eax,80002080h
out dx,eax
mov dx,0cfch
in al,dx
test al,1
jz fail

mov ax,5300h
xor bx,bx
int 15h
jc fail
cmp bx,504dh
jne fail
mov ax,5301h
xor bx,bx
int 15h
jc fail
mov ax,530eh
xor bx,bx
mov cx,102h
int 15h
jc fail
mov ax,5307h
mov bx,1
mov cx,3
int 15h
fail:
cli
hlt
jmp fail
times 510-($-$$) db 0
dw 0aa55h
