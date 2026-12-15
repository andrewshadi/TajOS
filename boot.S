/* Stage 1: load four contiguous stage-2 sectors into 0000:8000. */
.code16
.section .text
.global _start
_start:
    ljmp $0,$start
start:
    cli
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw $0x7c00,%sp
    cld
    sti
    movb %dl,drive
    movb $3,retries
retry:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    cmpb $0x80,drive
    jae read_edd
    movw $0x8000,%bx
    movw $0x0002,%cx
    xorw %dx,%dx
    movb drive,%dl
    movw $0x0204,%ax
    int $0x13
    jmp read_result
read_edd:
    /* BIOS hard-disk/USB-HDD: stage 2 at partition LBA 2048 + 1. */
    movw $4,dap+2
    movw $dap,%si
    movb drive,%dl
    movw $0x4200,%ax
    int $0x13
read_result:
    jnc loaded
    xorw %ax,%ax
    movw %ax,%ds
    movb drive,%dl
    int $0x13
    decb retries
    jnz retry
    movw $error,%si
print:
    lodsb
    testb %al,%al
    jz stop
    movw $7,%bx
    movb $0x0e,%ah
    int $0x10
    jmp print
stop:
    cli
    hlt
    jmp stop
loaded:
    xorw %ax,%ax
    movw %ax,%ds
    movb drive,%dl
    ljmp $0,$0x8000
drive: .byte 0
retries: .byte 0
error: .asciz "Stage 2 read error"
.balign 4
dap:
    .byte 0x10,0
    .word 4,0x8000,0
    .quad 2049
/* Reserve the MBR partition table (USB builder fills it). */
.org 446
.space 64
.org 510
.word 0xaa55
