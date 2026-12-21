; Read-only test MBR for a 100/16/63 fixed disk with zeroed payload.
bits 16
org 0x7c00

%define buffer 0x8000
%define sectors (100 * 16 * 63)

	cli
	xor ax, ax
	mov ss, ax
	mov sp, 0x7c00
	mov ds, ax
	mov es, ax
	cld
	sti

	mov si, buffer
	mov word [si], 0x1a
	mov ah, 0x48
	int 0x13
	jc fail
	cmp dword [si+16], sectors
	jne fail
	cmp dword [si+20], 0
	jne fail
	cmp word [si+24], 512
	jne fail
	mov si, edd
	call report
	push si

	; SeaBIOS reserves the final hard-disk cylinder in AH=08h.
	mov dl, 0x80
	mov ah, 8
	int 0x13
	jc fail
	cmp cx, (98 << 8) | 63
	jne fail
	cmp dh, 15
	jne fail
	pop si
	call report

	cli
	mov cx, 4
.cmos:
	lodsb
	out 0x70, al
	in al, 0x71
	cmp al, [si]
	jne fail
	inc si
	loop .cmos
	call report
	jmp select_drive
fail:
	mov si, failed
	jmp finish
select_drive:

	; Select LBA master. Read the device geometry and LBA sector count.
	mov dx, 0x3f6
	mov al, 2
	out dx, al
	mov dx, 0x1f6
	mov al, 0xe0
	out dx, al
	inc dx
	mov al, 0xec
	out dx, al
	call drq
	push ds
	pop es
	mov di, buffer
	mov bx, di
	mov cx, 256
	mov dl, 0xf0
	rep insw
	cmp word [bx+2], 100
	jne fail
	cmp word [bx+6], 16
	jne fail
	cmp word [bx+12], 63
	jne fail
	cmp dword [bx+120], sectors
	jne fail
	call report

	; ATA NOP is unsupported. ERR and ABRT must be visible without DRQ.
	mov dx, 0x1f7
	; The last IDENTIFY data word may precede task-file readiness.
	; The device ignores a command written while BSY is still set.
	call settled
	test al, 0x89
	jnz fail
	xor ax, ax
	out dx, al
	call settled
	and al, 0x89
	cmp al, 1
	jne fail
	mov dl, 0xf1
	in al, dx
	test al, 4
	jz fail
	call report
setup_irq:
	; Own INT 76h and enable IRQ14 on the slave and cascade on the master.
	mov dword [0x76*4], irq14
	mov al, 0xbf
	out 0xa1, al
	mov al, 0xfb
	out 0x21, al
	mov bp, 1
.read_two:
	mov dx, 0x3f6
	xor al, al
	out dx, al
	sti
	mov dx, 0x1f2
	mov al, 2
	out dx, al
	inc dx
	dec ax
	out dx, al
	xor al, al
	inc dx
	out dx, al
	inc dx
	out dx, al
	inc dx
	mov al, 0xe0
	out dx, al
	inc dx
	xor bx, bx
	mov al, 0x20
	out dx, al
	mov dx, 0x3f6
	mov cx, 4096
.wait_irq:
	in al, dx
	cmp bx, 1
	loopne .wait_irq
	jne fail
	cli
	call drq
	mov dl, 0xf0
	mov cx, bp
.read_word:
	in ax, dx
	test ax, ax
	jnz fail
	loop .read_word
	mov si, interrupt
	cmp bp, 1
	je .abort_read
	; The second DRQ must be for the next sector with one block left.
	call drq
	mov dl, 0xf2
	in al, dx
	cmp al, 1
	jne fail
	mov si, boundary
.abort_read:
	call report
	; Reset once inside sector one and once before draining sector two.
	mov dx, 0x3f6
	mov al, 6
	out dx, al
	mov cx, 16
.delay:
	in al, dx
	loop .delay
	mov al, 2
	out dx, al
	call settled
	and al, 0xc9
	cmp al, 0x40
	jne fail
	mov dx, 0x1f2
	in al, dx
	cmp al, 1
	jne fail
	inc dx
	in al, dx
	cmp al, 1
	jne fail
	cmp bp, 1
	mov bp, 256
	je .read_two
	mov si, reset
	call report
	jmp finish

irq14:
	push ax
	push dx
	mov dx, 0x1f7
	in al, dx
	inc bx
	mov al, 0x20
	out 0xa0, al
	out 0x20, al
	pop dx
	pop ax
	iret

drq:
	mov dx, 0x1f7
	call settled
	and al, 0x89
	cmp al, 8
	jne fail
	ret
settled:
	mov cx, 4096
.poll:
	in al, dx
	test al, 0x80
	loopnz .poll
	ret

finish:
	call report
	cli
	hlt
report:
	mov dx, 0x402
	mov al, 'A'
	out dx, al
	mov al, 'T'
	out dx, al
	mov al, 'A'
	out dx, al
	mov al, ' '
	out dx, al
.next:
	lodsb
	out dx, al
	cmp al, 10
	jne .next
	ret

edd db 'EDD',10
chs db 'CHS',10
geometry db 0x1b,100,0x1c,0,0x1d,16,0x23,63
rtc db 'CMOS',10
identify db 'ID',10
abort db 'ABRT',10
boundary db 'NEXT',10
interrupt db 'IRQ',10
reset db 'RESET',10
passed db 'PASS',10
failed db 'FAIL',10
times 510-($-$$) db 0
dw 0xaa55
