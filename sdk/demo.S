/* Assemble with: as --32 -o demo.o demo.S; ld -m elf_i386 -Ttext=0 --oformat=binary -o demo.bin demo.o */
.code32
.global _start
.text
_start:
    movl $6,%ebx
    imull $7,%ebx
    movl %ebx,0x2000
    movl 0x2000,%ebx
    movl $1,%eax
    int $0x80
    xorl %eax,%eax
    int $0x80
