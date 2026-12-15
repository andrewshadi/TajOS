/* Stage 2: BIOS CHS reads into low bounce buffer, then protected-mode
 * copies to 1 MiB. Return to real mode before every BIOS call. */
.code16
.section .text
.global _start
_start:
    cli
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw $0x7c00,%sp
    cld
    sti
    movb %dl,drive
    movw $0x0003,%ax
    int $0x10
    xorw %ax,%ax
    movw %ax,%ds
    int $0x12
    cmpw $576,%ax
    jb memory_error
    xorw %ax,%ax
    movw %ax,%ds
    /* BIOS E801 extended memory, fall back to legacy 0x88. KiB estimate. */
    movl $0,0x5200
    movw $0xe801,%ax
    int $0x15
    jc legacy_memory
    movw %cx,%si
    orw %dx,%si
    jnz memory_values
    movw %ax,%cx
    movw %bx,%dx
memory_values:
    movzwl %dx,%edx
    shll $6,%edx
    movzwl %cx,%ecx
    addl %ecx,%edx
    jmp store_memory
legacy_memory:
    movw $0x8800,%ax
    int $0x15
    jc memory_done
    movzwl %ax,%edx
store_memory:
    addl $1024,%edx
    xorw %ax,%ax
    movw %ax,%ds
    movl %edx,0x5200
memory_done:
    xorw %ax,%ax
    movw %ax,%ds
    cmpl $16384,0x5200
    jb memory_error
    cmpw $6,kernel_end_lba
    jb count_error
    cmpw $2880,kernel_end_lba
    ja count_error
    /* Enable A20 via BIOS then fast gate; check alias before copying. */
    movw $0x2401,%ax
    int $0x15
    inb $0x92,%al
    orb $2,%al
    andb $0xfe,%al
    outb %al,$0x92
    xorw %ax,%ax
    movw %ax,%ds
    movw $0xffff,%ax
    movw %ax,%es
    cli
    movb 0x6000,%al
    movb %es:0x6010,%ah
    movb $0,0x6000
    movb $0xff,%es:0x6010
    cmpb $0xff,0x6000
    movb %ah,%es:0x6010
    movb %al,0x6000
    sti
    je a20_error
    movl $0,checksum
    movw $5,lba
    movl $0x100000,destination
next_track:
    movb $3,retries
retry:
    xorw %ax,%ax
    movw %ax,%ds
    cmpb $0x80,drive
    jae read_edd
    /* CHS from LBA; count = min(remaining sectors, sectors left in track). */
    movw lba,%ax
    xorw %dx,%dx
    movw $18,%cx
    divw %cx
    movw $18,%bx
    subw %dx,%bx
    movw kernel_end_lba,%si
    subw lba,%si
    cmpw %si,%bx
    jbe count_ok
    movw %si,%bx
count_ok:
    movw %bx,count
    movb %dl,%cl
    incb %cl
    xorw %dx,%dx
    movw $2,%si
    divw %si
    movb %al,%ch
    movb %dl,%dh
    movb drive,%dl
    movw $0x1000,%ax
    movw %ax,%es
    xorw %bx,%bx
    movb count,%al
    movb $2,%ah
    int $0x13
    jmp read_result
read_edd:
    /* Read USB-HDD sectors via BIOS EDD; preserve relative kernel layout. */
    movw kernel_end_lba,%ax
    subw lba,%ax
    cmpw $18,%ax
    jbe edd_count_ok
    movw $18,%ax
edd_count_ok:
    movw %ax,count
    movw %ax,dap+2
    movzwl lba,%eax
    addl $2048,%eax
    movl %eax,dap+8
    movw $dap,%si
    movb drive,%dl
    movw $0x4200,%ax
    int $0x13
read_result:
    jnc copied_read
    xorw %ax,%ax
    movw %ax,%ds
    movb drive,%dl
    int $0x13
    decb retries
    jnz retry
    movw $disk_msg,%si
    jmp print_error
copied_read:
    xorw %ax,%ax
    movw %ax,%ds
    inb $0x92,%al
    orb $2,%al
    andb $0xfe,%al
    outb %al,$0x92
    /* The BIOS bounce buffer is at 0x10000, at most 18*512 bytes.
     * Temporarily mask NMI during mode switching. Restore on return. */
    cli
    inb $0x70,%al
    movb %al,cmos_index
    orb $0x80,%al
    outb %al,$0x70
    lgdt gdt_descriptor
    movl %cr0,%eax
    orl $1,%eax
    movl %eax,%cr0
    ljmpl $0x08,$copy32
.code32
copy32:
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movl $0x10000,%esi
    movl destination,%edi
    movzwl count,%ecx
    shll $7,%ecx
    cld
    /* Sum each padded kernel dword while copying. */
    movl checksum,%edx
copy_word:
    lodsl
    stosl
    addl %eax,%edx
    loop copy_word
    movl %edx,checksum
    movl %edi,destination
    ljmp $0x18,$return16
.code16
return16:
    movw $0x20,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movl %cr0,%eax
    andl $0xfffffffe,%eax
    movl %eax,%cr0
    ljmp $0,$real_again
real_again:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movb cmos_index,%al
    outb %al,$0x70
    sti
    movw count,%ax
    addw %ax,lba
    movw lba,%ax
    cmpw kernel_end_lba,%ax
    jb next_track
    movl checksum,%eax
    cmpl kernel_checksum,%eax
    jne checksum_error
    movl destination,%eax
    subl $0x100000,%eax
    movl %eax,0x5204
    /* Try 1280x1024, then 1024x768. Only linear 24/32bpp modes. */
    movw $0x11b,mode
try_video:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw $0x5000,%di
    movw $0x4f01,%ax
    movw mode,%cx
    int $0x10
    cmpw $0x004f,%ax
    jne fallback
    xorw %ax,%ax
    movw %ax,%ds
    testw $0x80,0x5000
    jz fallback
    cmpw $0x11b,mode
    jne small_mode
    cmpw $1280,0x5012
    jne fallback
    cmpw $1024,0x5014
    jne fallback
    jmp check_depth
small_mode:
    cmpw $1024,0x5012
    jne fallback
    cmpw $768,0x5014
    jne fallback
check_depth:
    movb 0x5019,%al
    cmpb $24,%al
    je set_video
    cmpb $32,%al
    jne fallback
set_video:
    movw $0x4f02,%ax
    movw mode,%bx
    orw $0x4000,%bx
    int $0x10
    cmpw $0x004f,%ax
    jne fallback
    xorw %ax,%ax
    movw %ax,%ds
    jmp video_ok
fallback:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x118,mode
    je video_error
    movw $0x118,mode
    jmp try_video
video_ok:
    inb $0x92,%al
    orb $2,%al
    andb $0xfe,%al
    outb %al,$0x92
    cli
    lgdt gdt_descriptor
    movl %cr0,%eax
    orl $1,%eax
    movl %eax,%cr0
    ljmpl $0x08,$protected
checksum_error:
    movw $checksum_msg,%si
    jmp print_error
memory_error:
    movw $memory_msg,%si
    jmp print_error
count_error:
    movw $count_msg,%si
    jmp print_error
a20_error:
    movw $a20_msg,%si
    jmp print_error
video_error:
    xorw %ax,%ax
    movw %ax,%ds
    movw $video_msg,%si
print_error:
    xorw %ax,%ax
    movw %ax,%ds
    cld
    lodsb
    testb %al,%al
    jz stop
    movw $7,%bx
    movb $0x0e,%ah
    int $0x10
    jmp print_error
stop:
    cli
    hlt
    jmp stop
.code32
protected:
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%fs
    movw %ax,%gs
    movw %ax,%ss
    movl $0x90000,%esp
    movl $0x100000,%eax
    jmp *%eax
.align 8
gdt:
    .quad 0
    .quad 0x00cf9a000000ffff
    .quad 0x00cf92000000ffff
    .quad 0x00009a000000ffff
    .quad 0x000092000000ffff
gdt_end:
gdt_descriptor:
    .word gdt_end-gdt-1
    .long gdt
mode: .word 0
lba: .word 0
count: .word 0
destination: .long 0
checksum: .long 0
drive: .byte 0
retries: .byte 0
cmos_index: .byte 0
video_msg: .asciz "VBE mode unavailable"
disk_msg: .asciz "Kernel disk read error"
memory_msg: .asciz "TajOS requires 16 MiB RAM"
count_msg: .asciz "Invalid kernel sector count"
a20_msg: .asciz "A20 gate unavailable"
checksum_msg: .asciz "Kernel checksum failed"
.balign 4
dap:
    .byte 0x10,0
    .word 0,0,0x1000
    .quad 0
.org 2040
.word 0x4a54
kernel_end_lba: .word 0
kernel_checksum: .long 0
