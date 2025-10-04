/* Minimal RV32I bare-metal (Spike RAM at 0x80000000) */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
  RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

/* Top of RAM = initial stack pointer */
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

  /* Zero-initialized */
  .bss (NOLOAD) : ALIGN(4) {
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    __bss_end = .;
  } > RAM

  /* End of image + heap bounds for _sbrk */
  _end = .;
  PROVIDE(end = _end);
  __heap_start = ALIGN(8);
  __heap_end   = _stack_top;
}

