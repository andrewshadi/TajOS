.code32
.section .text.entry,"ax"
.global _start
.extern kmain, __bss_start, __bss_end
_start:
    cld
    xorl %eax,%eax
    movl $__bss_start,%edi
    movl $__bss_end,%ecx
    subl %edi,%ecx
    rep stosb
    call kmain
1:  cli
    hlt
    jmp 1b
.section .note.GNU-stack,"",@progbits
