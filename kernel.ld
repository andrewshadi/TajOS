OUTPUT_FORMAT(elf32-i386)
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
  . = 0x100000;
  .text : { *(.text.entry) *(.text*) } :code
  .rodata : { *(.rodata*) } :code
  . = ALIGN(4096);
  __kernel_data_start = .;
  .data : { *(.data*) } :data
  ASSERT(. <= 0x300000, "Kernel file overlaps BSS")
  .video_buffers (NOLOAD) : { *(.video_buffers) } :data
  ASSERT(. <= 0x300000, "Video buffers overlap BSS")
  .bss 0x300000 (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) __bss_end = .; } :data
  ASSERT(__bss_end < 0x1000000, "Kernel BSS exceeds 16 MiB")
  /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) }
}
