OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)
SECTIONS { . = 0; .text : { *(.text.entry) *(.text._start) *(.text*) } .rodata : { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) } ASSERT(. <= 0xE000,"Program memory exceeds arena") }
