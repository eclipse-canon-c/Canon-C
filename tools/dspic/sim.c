/* sim.c -- linked into each test that MPLAB X's simulator runs for
 * dsPIC33 (tools/dspic/sim.py, VERIFY-358), with -Wl,--wrap=main,
 * -Wl,--wrap=exit and -Wl,--wrap=abort.
 *
 * XC-DSC's C library writes stdout and stderr to UART 1, whose bytes the
 * simulator puts into a file. Its start code drops what main returns, so
 * the wrappers print it, "canon-dspic: exit N", or "canon-dspic: abort",
 * each at the start of a line, as tools/avr/support.c does on AVR. Then
 * the program is at its end: canon_dspic_done(), where Microchip's
 * debugger, MDB, has a breakpoint, and whose own software breakpoint
 * halts the simulator if that one does not.
 */
#include <stdio.h>
#include <stdlib.h>

int __real_main(void);
int __wrap_main(void);
void __wrap_exit(int status) __attribute__((noreturn));
void __wrap_abort(void) __attribute__((noreturn));
void canon_dspic_done(void) __attribute__((noreturn, noinline));

void canon_dspic_done(void)
{
#ifndef CANON_DSPIC_NO_SOFTWARE_BREAKPOINT
    __builtin_software_breakpoint();
#endif
    for (;;) {
    }
}

int __wrap_main(void)
{
    __wrap_exit(__real_main());
}

void __wrap_exit(int status)
{
    (void)printf("\ncanon-dspic: exit %d\n", status);
    (void)fflush(stdout);
    canon_dspic_done();
}

void __wrap_abort(void)
{
    (void)printf("\ncanon-dspic: abort\n");
    (void)fflush(stdout);
    canon_dspic_done();
}
