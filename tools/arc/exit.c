/*
 * exit.c -- how a test ends on Synopsys's QEMU for ARC (tools/arc/arc.py,
 * VERIFY-306), linked into each test and the probe with -Wl,--wrap=_exit
 * and -Wl,--wrap=_kill.
 *
 * newlib 4.4.0's libgloss ends a program on nSIM by halting the CPU, not
 * by nSIM's exit system call (_exit in libgloss/arc/nsim-syscalls.c), and
 * QEMU ends a halt as the guest's shutdown, with status 0 (set_status32 in
 * the fork's target/arc/op_helper.c): VERIFY-305's probe returned 3, and
 * QEMU exited with 0. A fault ends there too, through crt0.S's vectors,
 * and so would have passed. Here exit() ends with nSIM's exit system call,
 * after a line of its own, "canon-arc: exit", and QEMU exits with the
 * program's status; abort() ends so too, with 128 and the signal, as a
 * shell has it. Status 0 without that line is a halt, which arc.py counts
 * as "halts", never as a pass.
 */

#define CANON_ARC_SYS_EXIT 1    /* nSIM's numbers, libgloss's nsim-syscall.h */
#define CANON_ARC_SYS_WRITE 4

void __wrap__exit(int status) __attribute__((noreturn));
int __wrap__kill(int pid, int sig);

/* nSIM's system call on the ARCv2, as libgloss makes it: the number in r8,
   the arguments from r0, then SWI, which QEMU's semihosting takes. */
static long canon_arc_syscall(long number, long a, long b, long c)
{
    register long r0 __asm__("r0") = a;
    register long r1 __asm__("r1") = b;
    register long r2 __asm__("r2") = c;
    register long r8 __asm__("r8") = number;

    __asm__ __volatile__("swi\n\tnop\n\tnop"
                         : "+r"(r0)
                         : "r"(r1), "r"(r2), "r"(r8)
                         : "memory");
    return r0;
}

void __wrap__exit(int status)
{
    static const char line[] = "\ncanon-arc: exit\n";

    canon_arc_syscall(CANON_ARC_SYS_WRITE, 1, (long)line, (long)(sizeof line - 1));
    canon_arc_syscall(CANON_ARC_SYS_EXIT, status, 0, 0);
    for (;;) {
    }
}

/* newlib's raise() and so abort() end here, for the program's own pid. */
int __wrap__kill(int pid, int sig)
{
    (void)pid;
    __wrap__exit(128 + sig);
}
