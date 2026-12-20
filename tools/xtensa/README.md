# The tests on ESP8266's core, Xtensa's LX106: `xtensa`

ESP8266, Espressif's Wi-Fi microcontroller, has Xtensa's LX106 for its
core: little-endian, the CALL0 ABI (no register windows), no FPU, no
divide instruction, and a trap on any unaligned access. The job `xtensa`
of `2 · Platforms` runs the tests on QEMU's model of it, the `lx106` CPU
on the `sim` machine (VERIFY-210). Ubuntu ships its compiler and C
library: `gcc-xtensa-lx106` (GCC 13.2.0, the core's configuration built
in) and `picolibc-xtensa-lx106-elf` (picolibc 1.8.6). The author's choice
of 2026-12-08: ESP32's core, the LX6, with register windows and an FPU, is
in neither Ubuntu nor QEMU 8.2, only in Espressif's own tools.

That libgcc lacks 24 routines: 32-bit division and remainder, the 32 by
32 to 64-bit multiply, 64-bit multiply and division, and the soft-float
addition, subtraction, multiply, double division and conversions; without
them nothing that divides or prints links. Twenty come from GCC's own
sources, the members of `libgcc/config/xtensa/lib1funcs.S` that give them,
taken from the release tarball Ubuntu's `gcc-13-source` ships (GCC
13.3.0) and assembled with the compiler's own definition of its core
(GCC's `xtensa-config-builtin.h` reads it); the other four, the 64-bit
multiply and divisions, are `libgcc.c`'s, on the routines libgcc does
have. `xtensa.py` builds them into `libcanon_libgcc.a` before the tests,
and says how many Ubuntu's libgcc lacks. Until VERIFY-312, `libgcc.c`'s
`__divdi3` gave `__divmoddi4` a null pointer for the remainder, which
libgcc2.c's stores through, unlike `__udivmoddi4`'s: the tests' first
signed 64-bit division, `saturating_test`'s (VERIFY-311's run), stopped
at address 0, exception 15.

| file | what |
|------|------|
| `start.S` | the reset vector at 0x50000000, in the `sim` machine's system ROM, where the LX106 starts after QEMU resets it; the stack, VECBASE at the vector table and PS (exceptions to the user vector, interrupts off); the kernel, user and double exception vectors; then picolibc's start, `_start`, which sets no stack itself |
| `sys.c` | picolibc's standard streams and system calls through QEMU's semihosting, SIMCALL: the output, the host's files where the test runs, the exit status; no `unlink`, `fstat` or `stat`, which QEMU's has not; any exception ends the run, its cause, EPC and address on the output, with exit status 70 |
| `libgcc.c` | the 64-bit multiply and divisions libgcc lacks |
| `xtensa.ld` | the reset vector in ROM; the program in 64 MB of system RAM at 0x60000000, each object's literals before its code, as L32R needs; the heap after it, the stack at the top |
| `qemu.sh` | QEMU, `-M sim -cpu lx106 -m 128M`, semihosting on; QEMU's exit status is the program's |
| `toolchain.cmake` | CMake's toolchain file: picolibc's specs, the link with the support files and `libcanon_libgcc.a`, `qemu.sh` to run a test |
| `pins.txt` | the tests that do not pass, and why |

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`), with
`CANON_LIFETIME_NO_ATOMICS` defined: the LX106 has no lock-free atomic.
Before the tests, a probe checks that QEMU and `qemu.sh` carry a
program's output and exit status, and prints the byte order, the type
sizes, plain `char`'s sign (unsigned here), a 64-bit division and a
double's quotient, which take the routines built here, and whether a file
written through semihosting reads back.

**The pins**, `pins.txt`: each line a test, the cores (`all`, `lx106`) and
build types it holds for, and what the test does there (`not-built`,
`fails N`, N the lines of its output that begin with `FAIL`, or
`times-out`), and why. A test the pins do not name must pass. An outcome
other than its pin's is a difference, which fails the job unless the run
is `--report-only`.

    python3 tools/xtensa/xtensa.py run lx106 [BUILD...] [--report-only]
    python3 tools/xtensa/xtensa.py check

`run` builds into `xtensa_out/`, run from the repository's root; locally,
on Ubuntu 24.04: `gcc-xtensa-lx106`, `binutils-xtensa-lx106`,
`picolibc-xtensa-lx106-elf`, `qemu-system-misc` and `gcc-13-source`.
`check` is `8 · Records'`.

**Runs.** From VERIFY-210's run 1, enforced: the pins measured before it
with the same packages. The predictions and their scores are in
`docs/deviations.md`.
