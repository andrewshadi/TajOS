.code32
.section .text
.global timer_irq
.extern schedule_irq
timer_irq:
    testb $3,4(%esp)
    jnz native_timer
    cld
    pusha
    pushl %esp
    call schedule_irq
    movl %eax,%esp
    popa
    iret

.extern exception_panic
exception_0:
    cli
    pushl $0
    pushl $0
    jmp exception_common
exception_1:
    cli
    pushl $0
    pushl $1
    jmp exception_common
exception_2:
    cli
    pushl $0
    pushl $2
    jmp exception_common
exception_3:
    cli
    pushl $0
    pushl $3
    jmp exception_common
exception_4:
    cli
    pushl $0
    pushl $4
    jmp exception_common
exception_5:
    cli
    pushl $0
    pushl $5
    jmp exception_common
exception_6:
    cli
    pushl $0
    pushl $6
    jmp exception_common
exception_7:
    cli
    pushl $0
    pushl $7
    jmp exception_common
exception_8:
    cli
    pushl $8
    jmp exception_common
exception_9:
    cli
    pushl $0
    pushl $9
    jmp exception_common
exception_10:
    cli
    pushl $10
    jmp exception_common
exception_11:
    cli
    pushl $11
    jmp exception_common
exception_12:
    cli
    pushl $12
    jmp exception_common
exception_13:
    cli
    pushl $13
    jmp exception_common
exception_14:
    cli
    pushl $14
    jmp exception_common
exception_15:
    cli
    pushl $0
    pushl $15
    jmp exception_common
exception_16:
    cli
    pushl $0
    pushl $16
    jmp exception_common
exception_17:
    cli
    pushl $17
    jmp exception_common
exception_18:
    cli
    pushl $0
    pushl $18
    jmp exception_common
exception_19:
    cli
    pushl $0
    pushl $19
    jmp exception_common
exception_20:
    cli
    pushl $0
    pushl $20
    jmp exception_common
exception_21:
    cli
    pushl $21
    jmp exception_common
exception_22:
    cli
    pushl $0
    pushl $22
    jmp exception_common
exception_23:
    cli
    pushl $0
    pushl $23
    jmp exception_common
exception_24:
    cli
    pushl $0
    pushl $24
    jmp exception_common
exception_25:
    cli
    pushl $0
    pushl $25
    jmp exception_common
exception_26:
    cli
    pushl $0
    pushl $26
    jmp exception_common
exception_27:
    cli
    pushl $0
    pushl $27
    jmp exception_common
exception_28:
    cli
    pushl $0
    pushl $28
    jmp exception_common
exception_29:
    cli
    pushl $29
    jmp exception_common
exception_30:
    cli
    pushl $30
    jmp exception_common
exception_31:
    cli
    pushl $0
    pushl $31
    jmp exception_common
exception_common:
    testb $3,12(%esp)
    jnz native_trap
    cld
    movl %esp,%eax
    pushl %eax
    call exception_panic
1:  cli
    hlt
    jmp 1b
.global exception_stubs
.section .rodata
.align 4
exception_stubs:
    .long exception_0
    .long exception_1
    .long exception_2
    .long exception_3
    .long exception_4
    .long exception_5
    .long exception_6
    .long exception_7
    .long exception_8
    .long exception_9
    .long exception_10
    .long exception_11
    .long exception_12
    .long exception_13
    .long exception_14
    .long exception_15
    .long exception_16
    .long exception_17
    .long exception_18
    .long exception_19
    .long exception_20
    .long exception_21
    .long exception_22
    .long exception_23
    .long exception_24
    .long exception_25
    .long exception_26
    .long exception_27
    .long exception_28
    .long exception_29
    .long exception_30
    .long exception_31
.section .note.GNU-stack,"",@progbits

.section .text
.global native_enter,native_syscall
.extern native_dispatch
native_enter:
    pushfl
    cli
    pusha
    movl %esp,native_saved_sp
    pushl $0x23
    pushl $0xfff0
    pushl $0x202
    pushl $0x1b
    pushl $0
    movw $0x23,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%fs
    movw %ax,%gs
    xorl %eax,%eax
    xorl %ebx,%ebx
    xorl %ecx,%ecx
    xorl %edx,%edx
    xorl %esi,%esi
    xorl %edi,%edi
    xorl %ebp,%ebp
    iret
native_syscall:
    pushl $0
    pushl $128
    jmp native_trap
native_timer:
    pushl $0
    pushl $32
native_trap:
    cld
    pusha
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%fs
    movw %ax,%gs
    pushl %esp
    call native_dispatch
    addl $4,%esp
    testl %eax,%eax
    jnz native_resume
    movw $0x23,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%fs
    movw %ax,%gs
    popa
    addl $8,%esp
    iret
native_resume:
    movl native_saved_sp,%esp
    popa
    popfl
    ret
.section .bss
.align 4
native_saved_sp: .long 0
