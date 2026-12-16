bits 16
org 7c00h
cli
xor ax,ax
mov ss,ax
mov sp,7c00h
mov ds,ax
sti
cld
mov ax,3
int 10h
mov si,ready
call show
call waitkey
mov si,empty
call show
call waitkey
xor ax,ax
mov dx,8
.outer:
xor cx,cx
.inner:
add ax,3
xor ax,5555h
xor ax,5555h
loop .inner
dec dx
jnz .outer
test ax,ax
jnz bad
mov si,compute
call show
call waitkey
mov ax,0b800h
call paint
mov si,ram
call show
call waitkey
mov cx,40000
.io:
in al,61h
loop .io
mov si,ports
call show
call waitkey
mov ax,0b800h
mov es,ax
mov di,1600
mov word [es:di],0754h
mov cx,40000
.read:
mov ax,[es:di]
cmp ax,0754h
jne bad
loop .read
mov si,video
call show
.here: hlt
jmp .here
bad:
mov si,fail
call show
jmp short bad
paint:
mov es,ax
mov dx,20
mov ax,0741h
.line:
xor di,di
mov cx,2000
.again:
mov [es:di],ax
add di,2
loop .again
inc ax
dec dx
jnz .line
dec ax
cmp [es:3998],ax
jne bad
ret
waitkey:
xor ah,ah
int 16h
cmp al,'x'
jne bad
cli
ret
show:
sti
cld
xor ax,ax
mov ds,ax
.loop:
lodsb
test al,al
jz .out
mov ah,0eh
mov bx,7
int 10h
jmp .loop
.out: ret
ready db 'MARK0',0
empty db 'MARK1',0
compute db 'MARK2',0
ram db 'MARK3',0
ports db 'MARK4',0
video db 'MARK5',0
fail db 'FAILED',0
times 510-($-$$) db 0
dw 0aa55h
