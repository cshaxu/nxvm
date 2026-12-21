; Boot twice from a private Overlay. Sector 2 survives CF9 only in memory.
bits 16
org 7c00h
cli
xor ax,ax
mov ds,ax
mov es,ax
mov ss,ax
mov sp,7c00h
sti
mov bx,600h
mov cx,2
xor dh,dh
mov ax,201h
int 13h
jc fail
cmp byte [600h],42h
je second
mov byte [600h],42h
mov ax,301h
int 13h
jc fail
mov dx,402h
mov si,reset
.next: lodsb
out dx,al
cmp al,10
jne .next
mov dx,0cf9h
mov al,6
out dx,al
cli
hlt
fail: cli
hlt
second:
cli
; Drive select is readable even with no floppy inserted. Preserve reset and IRQ enable.
mov dx,3f2h
in al,dx
mov ah,al
xor al,1
out dx,al
in al,dx
xor al,1
cmp al,ah
jne fail
out dx,al
mov al,2
out 92h,al
lgdt [gdtp]
mov eax,cr0
or al,1
mov cr0,eax
jmp dword 8:pm
align 8
gdt: dq 0,0xcf9b000000ffff,0xcf93000000ffff
gdtp: dw 23
dd gdt
idtp: dw 7ffh
dd 800h
bits 32
pm:
mov ax,16
mov ds,ax
mov es,ax
mov ss,ax
mov esp,7000h
lidt [idtp]
mov dword [800h+49h*8],80000h+isr
mov dword [804h+49h*8],8e00h
mov ebx,0fee00000h
mov dword [ebx+0f0h],1ffh
mov dword [ebx+80h],0
mov al,70h
out 22h,al
mov al,1
out 23h,al
mov esi,0fec00000h
mov dword [esi],22h
mov dword [esi+10h],0a049h
mov dx,0b000h
mov ax,1
out dx,ax
mov dx,0b008h
in eax,dx
mov edi,eax
mov dx,0b002h
mov ax,1
out dx,ax
sti
hlt
cli
mov dx,0b008h
in eax,dx
xor eax,edi
test eax,800000h
jz broken
test dword [esi+10h],4000h
jnz broken
mov esi,success
mov dx,402h
.next: lodsb
out dx,al
cmp al,10
jne .next
mov dx,0b004h
mov ax,3400h
out dx,ax
broken: hlt
jmp broken
isr:
mov dx,0b000h
in ax,dx
test ax,1
jz broken
test dword [esi+10h],4000h
jz broken
out dx,ax
in ax,dx
test ax,1
jnz broken
mov dword [ebx+0b0h],0
iretd
reset db 'PM RESET',10
success db 'PM SCI',10
times 510-($-$$) db 0
dw 0aa55h
