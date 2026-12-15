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
    /* Let the user choose a resolution before entering protected mode. */
    cmpw $0,forced_video
    jne display_probe
    movw $display_menu,%si
menu_print:
    lodsb
    testb %al,%al
    jz menu_wait
    movw $0x0007,%bx
    movb $0x0e,%ah
    int $0x10
    jmp menu_print
menu_wait:
    movw 0x046c,%dx
menu_poll:
    movb $1,%ah
    int $0x16
    jz menu_clock
    xorw %ax,%ax
    int $0x16
    cmpb $13,%al
    je display_probe
    cmpb : prefer 16:9, retain legacy fallback.
     * Controller info at 5400h, mode info at 5000h, boot data at 5200h. */
    xorw %ax,%ax
    movw %ax,%es
    movl $0x32454256,0x5400
    movw $0x5400,%di
    movw $0x4f00,%ax
    int $0x10
    cmpw $0x004f,%ax
    jne legacy_video
    xorw %ax,%ax
    movw %ax,%ds
    cmpl $0x41534556,0x5400
    jne legacy_video
    movl 0x540e,%eax
    testl %eax,%eax
    jz legacy_video
    movl %eax,mode_list
    movw menu_choice,%ax
    movw %ax,video_choice
    cmpw $0,forced_video
    je next_resolution
    movw $6,video_choice
    cmpw $640,forced_video
    je next_resolution
    movw $5,video_choice
next_resolution:
    movw video_choice,%bx
    cmpw $7,%bx
    jae legacy_video
    shlw $2,%bx
    movw wide_sizes(%bx),%ax
    movw %ax,wanted_w
    movw wide_sizes+2(%bx),%ax
    movw %ax,wanted_h
    movl mode_list,%eax
    movl %eax,mode_cursor
    movw $512,mode_remaining
next_mode:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0,mode_remaining
    je next_resolution_done
    decw mode_remaining
    lesw mode_cursor,%bx
    movw %es:(%bx),%cx
    addw $2,mode_cursor
    jnc mode_ptr_ok
    addw $0x1000,mode_cursor+2
mode_ptr_ok:
    cmpw $0xffff,%cx
    je next_resolution_done
    movw %cx,mode
    call query_video
    jc next_mode
    call set_video_mode
    jnc video_ok
    jmp next_mode
next_resolution_done:
    cmpw $0,forced_video
    jne video_error
    incw video_choice
    jmp next_resolution
legacy_video:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $640,forced_video
    je legacy_640
    cmpw $800,forced_video
    je legacy_800
    movw %ax,%ds
    movw $0x11b,mode
    movw $1280,wanted_w
    movw $1024,wanted_h
    call query_video
    jc smaller_video
    call set_video_mode
    jnc video_ok
smaller_video:
    movw $0x118,mode
    movw $1024,wanted_w
    movw $768,wanted_h
    call query_video
    jc legacy_800
    call set_video_mode
    jnc video_ok
legacy_800:
    movw $0x115,mode
    movw $800,wanted_w
    movw $600,wanted_h
    call query_video
    jc legacy_640
    call set_video_mode
    jnc video_ok
legacy_640:
    movw $0x112,mode
    movw $640,wanted_w
    movw $480,wanted_h
    call query_video
    jc video_error
    call set_video_mode
    jc video_error
    jmp video_ok
query_video:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw $0x5000,%di
    movw $0x4f01,%ax
    movw mode,%cx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    movw 0x5000,%ax
    andw $0x91,%ax
    cmpw $0x91,%ax
    jne reject_mode
    movw wanted_w,%ax
    cmpw %ax,0x5012
    jne reject_mode
    movw wanted_h,%ax
    cmpw %ax,0x5014
    jne reject_mode
    cmpb $6,0x501b
    jne reject_mode
    cmpl $0,0x5028
    je reject_mode
    movb 0x5019,%al
    cmpb $24,%al
    je accept_mode
    cmpb $32,%al
    jne reject_mode
accept_mode:
    clc
    ret
reject_mode:
    stc
    ret
set_video_mode:
    movw $0x4f02,%ax
    movw mode,%bx
    orw $0x4000,%bx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    clc
    ret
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
wide_sizes: .word 1920,1080,1600,900,1280,720,1280,1024,1024,768,800,600,640,480
wanted_w: .word 0
wanted_h: .word 0
video_choice: .word 0
menu_choice: .word 0
display_menu: .asciz "\r\nTajOS display (4s): 0 Auto  1 1920x1080  2 1600x900\r\n3 1280x720  4 1280x1024  5 1024x768  6 800x600  7 640x480\r\nEnter = Auto; unavailable modes fall back.\r\n"
mode_remaining: .word 0
mode_list: .long 0
mode_cursor: .long 0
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
.org 2038
forced_video: .word 0
.org 2040
.word 0x4a54
kernel_end_lba: .word 0
kernel_checksum: .long 0
0',%al
    je display_probe
    subb : prefer 16:9, retain legacy fallback.
     * Controller info at 5400h, mode info at 5000h, boot data at 5200h. */
    xorw %ax,%ax
    movw %ax,%es
    movl $0x32454256,0x5400
    movw $0x5400,%di
    movw $0x4f00,%ax
    int $0x10
    cmpw $0x004f,%ax
    jne legacy_video
    xorw %ax,%ax
    movw %ax,%ds
    cmpl $0x41534556,0x5400
    jne legacy_video
    movl 0x540e,%eax
    testl %eax,%eax
    jz legacy_video
    movl %eax,mode_list
    movw $0,video_choice
    cmpw $0,forced_video
    je next_resolution
    movw $6,video_choice
    cmpw $640,forced_video
    je next_resolution
    movw $5,video_choice
next_resolution:
    movw video_choice,%bx
    cmpw $7,%bx
    jae legacy_video
    shlw $2,%bx
    movw wide_sizes(%bx),%ax
    movw %ax,wanted_w
    movw wide_sizes+2(%bx),%ax
    movw %ax,wanted_h
    movl mode_list,%eax
    movl %eax,mode_cursor
    movw $512,mode_remaining
next_mode:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0,mode_remaining
    je next_resolution_done
    decw mode_remaining
    lesw mode_cursor,%bx
    movw %es:(%bx),%cx
    addw $2,mode_cursor
    jnc mode_ptr_ok
    addw $0x1000,mode_cursor+2
mode_ptr_ok:
    cmpw $0xffff,%cx
    je next_resolution_done
    movw %cx,mode
    call query_video
    jc next_mode
    call set_video_mode
    jnc video_ok
    jmp next_mode
next_resolution_done:
    cmpw $0,forced_video
    jne video_error
    incw video_choice
    jmp next_resolution
legacy_video:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $640,forced_video
    je legacy_640
    cmpw $800,forced_video
    je legacy_800
    movw %ax,%ds
    movw $0x11b,mode
    movw $1280,wanted_w
    movw $1024,wanted_h
    call query_video
    jc smaller_video
    call set_video_mode
    jnc video_ok
smaller_video:
    movw $0x118,mode
    movw $1024,wanted_w
    movw $768,wanted_h
    call query_video
    jc legacy_800
    call set_video_mode
    jnc video_ok
legacy_800:
    movw $0x115,mode
    movw $800,wanted_w
    movw $600,wanted_h
    call query_video
    jc legacy_640
    call set_video_mode
    jnc video_ok
legacy_640:
    movw $0x112,mode
    movw $640,wanted_w
    movw $480,wanted_h
    call query_video
    jc video_error
    call set_video_mode
    jc video_error
    jmp video_ok
query_video:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw $0x5000,%di
    movw $0x4f01,%ax
    movw mode,%cx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    movw 0x5000,%ax
    andw $0x91,%ax
    cmpw $0x91,%ax
    jne reject_mode
    movw wanted_w,%ax
    cmpw %ax,0x5012
    jne reject_mode
    movw wanted_h,%ax
    cmpw %ax,0x5014
    jne reject_mode
    cmpb $6,0x501b
    jne reject_mode
    cmpl $0,0x5028
    je reject_mode
    movb 0x5019,%al
    cmpb $24,%al
    je accept_mode
    cmpb $32,%al
    jne reject_mode
accept_mode:
    clc
    ret
reject_mode:
    stc
    ret
set_video_mode:
    movw $0x4f02,%ax
    movw mode,%bx
    orw $0x4000,%bx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    clc
    ret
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
wide_sizes: .word 1920,1080,1600,900,1280,720,1280,1024,1024,768,800,600,640,480
wanted_w: .word 0
wanted_h: .word 0
video_choice: .word 0
mode_remaining: .word 0
mode_list: .long 0
mode_cursor: .long 0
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
.org 2038
forced_video: .word 0
.org 2040
.word 0x4a54
kernel_end_lba: .word 0
kernel_checksum: .long 0
1',%al
    cmpb $6,%al
    ja menu_clock
    xorb %ah,%ah
    movw %ax,menu_choice
    jmp display_probe
menu_clock:
    movw 0x046c,%ax
    subw %dx,%ax
    cmpw $73,%ax
    jb menu_poll
display_probe:
    /* Enumerate advertised VBE modes: prefer 16:9, retain legacy fallback.
     * Controller info at 5400h, mode info at 5000h, boot data at 5200h. */
    xorw %ax,%ax
    movw %ax,%es
    movl $0x32454256,0x5400
    movw $0x5400,%di
    movw $0x4f00,%ax
    int $0x10
    cmpw $0x004f,%ax
    jne legacy_video
    xorw %ax,%ax
    movw %ax,%ds
    cmpl $0x41534556,0x5400
    jne legacy_video
    movl 0x540e,%eax
    testl %eax,%eax
    jz legacy_video
    movl %eax,mode_list
    movw $0,video_choice
    cmpw $0,forced_video
    je next_resolution
    movw $6,video_choice
    cmpw $640,forced_video
    je next_resolution
    movw $5,video_choice
next_resolution:
    movw video_choice,%bx
    cmpw $7,%bx
    jae legacy_video
    shlw $2,%bx
    movw wide_sizes(%bx),%ax
    movw %ax,wanted_w
    movw wide_sizes+2(%bx),%ax
    movw %ax,wanted_h
    movl mode_list,%eax
    movl %eax,mode_cursor
    movw $512,mode_remaining
next_mode:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0,mode_remaining
    je next_resolution_done
    decw mode_remaining
    lesw mode_cursor,%bx
    movw %es:(%bx),%cx
    addw $2,mode_cursor
    jnc mode_ptr_ok
    addw $0x1000,mode_cursor+2
mode_ptr_ok:
    cmpw $0xffff,%cx
    je next_resolution_done
    movw %cx,mode
    call query_video
    jc next_mode
    call set_video_mode
    jnc video_ok
    jmp next_mode
next_resolution_done:
    cmpw $0,forced_video
    jne video_error
    incw video_choice
    jmp next_resolution
legacy_video:
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $640,forced_video
    je legacy_640
    cmpw $800,forced_video
    je legacy_800
    movw %ax,%ds
    movw $0x11b,mode
    movw $1280,wanted_w
    movw $1024,wanted_h
    call query_video
    jc smaller_video
    call set_video_mode
    jnc video_ok
smaller_video:
    movw $0x118,mode
    movw $1024,wanted_w
    movw $768,wanted_h
    call query_video
    jc legacy_800
    call set_video_mode
    jnc video_ok
legacy_800:
    movw $0x115,mode
    movw $800,wanted_w
    movw $600,wanted_h
    call query_video
    jc legacy_640
    call set_video_mode
    jnc video_ok
legacy_640:
    movw $0x112,mode
    movw $640,wanted_w
    movw $480,wanted_h
    call query_video
    jc video_error
    call set_video_mode
    jc video_error
    jmp video_ok
query_video:
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw $0x5000,%di
    movw $0x4f01,%ax
    movw mode,%cx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    movw 0x5000,%ax
    andw $0x91,%ax
    cmpw $0x91,%ax
    jne reject_mode
    movw wanted_w,%ax
    cmpw %ax,0x5012
    jne reject_mode
    movw wanted_h,%ax
    cmpw %ax,0x5014
    jne reject_mode
    cmpb $6,0x501b
    jne reject_mode
    cmpl $0,0x5028
    je reject_mode
    movb 0x5019,%al
    cmpb $24,%al
    je accept_mode
    cmpb $32,%al
    jne reject_mode
accept_mode:
    clc
    ret
reject_mode:
    stc
    ret
set_video_mode:
    movw $0x4f02,%ax
    movw mode,%bx
    orw $0x4000,%bx
    int $0x10
    movw %ax,%bx
    xorw %ax,%ax
    movw %ax,%ds
    cmpw $0x004f,%bx
    jne reject_mode
    clc
    ret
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
wide_sizes: .word 1920,1080,1600,900,1280,720,1280,1024,1024,768,800,600,640,480
wanted_w: .word 0
wanted_h: .word 0
video_choice: .word 0
mode_remaining: .word 0
mode_list: .long 0
mode_cursor: .long 0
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
.org 2038
forced_video: .word 0
.org 2040
.word 0x4a54
kernel_end_lba: .word 0
kernel_checksum: .long 0
