# The tests on TriCore: `tricore`

TriCore is the CPU core of Infineon's AURIX microcontrollers, made for
cars and industrial control. GCC has no TriCore
port upstream, nor Ubuntu a TriCore compiler. The job `tricore`
(`2 · Platforms`, '15, VERIFY-308) builds the community's GCC for it,
[NoMore201/tricore-gcc-toolchain](https://github.com/NoMore201/tricore-gcc-toolchain)'s
tag 13.4.1, which carries HighTec's port, from its sources, and runs the
tests on Ubuntu's QEMU 8.2, which models TriCore: the author's choice of
2026-11-23 (`docs/architectures.md`), taken up on 2026-12-19.

| core | flags | run on |
|------|-------|--------|
| `tc161` | `-mcpu=tc27xx`: TriCore 1.6.1, the AURIX TC2x's core; `CANON_LIFETIME_NO_ATOMICS` | `qemu-system-tricore -M tricore_testboard -cpu tc27x` |
| `tc162` | `-mcpu=tc39xx`: TriCore 1.6.2, the AURIX TC3x's core; `CANON_LIFETIME_NO_ATOMICS` | `qemu-system-tricore -M tricore_testboard -cpu tc37x` |

| file | what |
|------|------|
| `build-toolchain.sh` | the toolchain: binutils 2.40.50 (NoMore201/tricore-binutils-gdb), GCC 13.4.1 (NoMore201/tricore-gcc) and newlib 4.2.0 with libgloss's libos (EEESlab/tricore-newlib-cygwin), each fetched at the commit tag 13.4.1 pins, and built as the toolchain's `Makefile.in` builds them, but C only, with Ubuntu's GMP, MPFR and MPC, without `-g` in the target libraries, with `t-tricore`'s 32 multilibs, as the community builds it (36 minutes, VERIFY-308); kept in the Actions cache |
| `sys.c` | the tests' system calls: `write()` to a buffer that `tricore.py` reads at a breakpoint, `_exit` the same way, a file's `open()`, `close()`, `read()`, `write()`, `lseek()`, `unlink()` and `rename()` as requests that `tricore.py` does on the host's files (VERIFY-309), `main` wrapped so that its return goes through `exit()`, `abort()` ending with 134; libos's for the rest |
| `testboard.x` | the memory of QEMU's `tricore_testboard`, in place of the device's `memory-<device>.x`: code at 0x80000000 (2 MB), the data, 512 KB of stack and 3 MB of heap at 0xa1000000 (4 MB), the context save areas (32 KB) at 0xd0000000 |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, the link and the emulator, which `tricore.py` gives it |
| `tricore.py` | the run: a probe and two controls, then the tests at the four build types, each outcome held against `pins.txt`; and `exec`, the tests' emulator |
| `pins.txt` | the tests that do not pass, and why: one line, `stopwatch_test` not built, VERIFY-309's outcome, held since VERIFY-310 |

**Output and exit status.** QEMU's `tricore_testboard` has RAM and a
device that ends QEMU with the word written to it, but no UART, and QEMU
has no semihosting for TriCore. The toolchain's libos does its I/O by
stopping at a `debug` instruction for a debugger to serve it (HighTec's
virtual I/O), and QEMU runs `debug` as a nop. So `tricore.py exec` starts
QEMU frozen, with its GDB stub on a Unix socket, and sets breakpoints:
at `canon_tc_put`, which `sys.c`'s `write()` calls with the bytes in
`canon_tc_out`, read there and printed; at `canon_tc_exit`, which its
`_exit` calls with the status in `canon_tc_status`, which `exec` exits
with; at `canon_tc_call`, which a file's calls make with their request in
`canon_tc_req`, done there on the host's files, in the test's working
directory, and its result and error, and a read's bytes, written back
(VERIFY-309); and at each of the eight entries of the trap table of the
toolchain's crt0, `first_trap_table`, where a trap ends the test as
`traps`, with its class and identification number (TIN), not as a pass.
These were measured on Ubuntu's QEMU 8.2.2 with programs made by hand
before VERIFY-308: a breakpoint where QEMU stopped stops it again on
continuing, so `exec` steps past it first; a word that is no instruction,
`0x00000031`, raises class 2, TIN 1 (IOPC), and `syscall 7` class 6,
TIN 7; a write costs about 0.6 ms.

**The link.** The toolchain's driver gives the start file,
`crt0-<device>.o`, which sets up the stacks, the context save areas, the
trap table and the data, calls `main` and jumps to `_exit` with its
value, and the C library, `-lc -los -lm`. `-T testboard.x` replaces the
device's memory map, `-Wl,--wrap=main`, `-Wl,--wrap=_exit` and
`-Wl,--wrap=rename` put `sys.c`'s in their place, and
`tools/msp430/tmpfile.c` (`-Wl,--wrap=tmpfile`) gives `tmpfile()` a
stream in memory, as at MSP430 and LEON3. newlib makes `rename()` of
`link()` and `unlink()`, and libos's `link()` calls `abort()`: at
VERIFY-308's run impl_defined_test ended there, with 134. `sys.c`'s is
POSIX's, the host's `rename`, which replaces a file the new name has.
Before VERIFY-309 there was no file system, and scope_test, file_test and
impl_defined_test failed at their files.

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that the GDB stub carries a program's output
and exit status, and prints the core and the device as the compiler has
them, the type sizes, `char`'s sign, the atomics' lock-free levels, a
double's division, a 64-bit product, whether the heap gives 1 MB, and
whether a file is written and read back, renamed and removed; and two
controls, `abort()`, which must end with
134, and a word that is no instruction, which must trap, class 2, TIN 1.
The probe then runs one loop at `-O2`, `-O3` and `-Os`, items moved one place
on, downwards, `w[i] = w[i - 1]`: at `-Os` GCC 13.4.1 read `w[i - 2]` in two of
the tests (VERIFY-411), whose own loops go upwards since. No header of the
library has such a loop. What the probe finds is printed, with the code where
it is wrong, and not held.

**The pins**, `pins.txt`: each line a test, the cores (`all`, `tc161`,
`tc162`) and the build types it holds for, and what the test does there
(`not-built`, `fails N`, N the lines of its output that begin with
`FAIL`, `traps`, or `times-out`). A test no line names must pass. They
are VERIFY-309's outcomes, and since VERIFY-310 an outcome other than its
pin's fails the run (`tricore.py`'s `ENFORCE`): at both cores and every
build type 62 of 63 pass, and `stopwatch_test` is not built, as newlib
4.2.0 declares no `clock_gettime` for TriCore. `8 · Records` checks the
pins (`tricore.py check`).

    python3 tools/tricore/tricore.py run tc161 [BUILD...] [--report-only]
    python3 tools/tricore/tricore.py exec tc161 ELF
    python3 tools/tricore/tricore.py check
