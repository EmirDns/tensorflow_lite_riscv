/* Minimal RV32I bare-metal for Spike (RAM at 0x80000000) */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY {
  RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

/* Top of RAM = initial SP */
_stack_top = ORIGIN(RAM) + LENGTH(RAM);
PROVIDE(__stack = _stack_top);

SECTIONS
{
  /* Code + const */
  .text : {
    *(.text .text.*)
    *(.rodata .rodata.*)
  } > RAM

  /* Writable data */
  .data : ALIGN(4) {
    __data_start = .;
    *(.data .data.*)
    __data_end = .;
  } > RAM

  /* HTIF: collect user-defined symbol vars placed in .tohost */
  .tohost ALIGN(8) : {
    /* Keep so --gc-sections cannot discard */
    KEEP(*(.tohost))
  } > RAM

  /* Signature block to read result after run (8 bytes) */
  .signature ALIGN(16) : {
    /* Export a symbol so C++ can take &begin_signature */
    PROVIDE(begin_signature = .);
    /* Make it PROGBITS by emitting two zero words (done marker, digit) */
    LONG(0)
    LONG(0)
  } > RAM

  /* Zero-initialized */
  .bss (NOLOAD) : ALIGN(4) {
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    __bss_end = .;
  } > RAM

  /* End-of-image + heap bounds (for _sbrk if you add it) */
  _end = .;
  PROVIDE(end = _end);
  __heap_start = ALIGN(8);
  __heap_end   = _stack_top;
}

