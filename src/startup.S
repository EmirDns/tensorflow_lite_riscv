/* startup.S — RV32 minimal: set SP, clear .bss, call main, then halt */
    .section .text
    .globl _start
_start:
    /* Set stack pointer to top of RAM (_stack_top from linker) */
    la      sp, _stack_top

    /* Zero the .bss section so uninitialized globals start at 0 */
    la      t0, __bss_start
    la      t1, __bss_end
    beq     t0, t1, bss_clear_done

bss_clear_loop:
    sw      x0, 0(t0)
    addi    t0, t0, 4      /* advance one 32-bit word */
    bltu    t0, t1, bss_clear_loop

bss_clear_done:
    /* Enter C/C++ main */
    call    main           /* a0 may carry a return code */

hang:
    j       hang           /* or replace with an HTIF/ECALL exit if desired */

