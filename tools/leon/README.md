# The tests on SPARC LEON3 under QEMU: `leon`

LEON3 is the processor of Europe's spacecraft: SPARC V8, 32-bit,
big-endian, with register windows, and a trap on any unaligned access.
The job `leon` of `2 · Platforms` runs the tests on QEMU's model of it,
`leon3_generic` (VERIFY-207). No package ships a compiler for SPARC on
bare metal, but Ubuntu ships the sources of one: `tools/renesas/build.sh`
builds binutils 2.42, GCC 13.3.0 (C) and newlib 4.4.0 for `sparc-elf`
from the release tarballs of Ubuntu's `binutils-source`, `gcc-13-source`,
`newlib-source` and `gdb-source`, as it builds the Renesas cores' and
PowerPC's: the author's choice of 2026-12-08, in place of the LEON
vendor's toolchain. Each test of `CMakeLists.txt` is built with it,
`-mcpu=leon3` (the FPU, hard float, and CASA), and run under
`qemu-system-sparc`. A test passes when it exits with status 0.

| file | what |
|------|------|
| `start.S` | the trap table: the window overflow and underflow traps, which the register windows need; `ta 3`'s flush of the windows, which newlib's `setjmp` uses; any other trap ends the run, its type and PC on the UART, with exit status 70. Then the set-up: interrupts masked, the FPU on, the windows counted (8), CWP 0, the stack at the top of RAM |
| `leon3.c` | newlib's system calls: the output to the first APBUART, which QEMU carries to its standard output; no input and no file system (a file cannot be opened: `ENOSYS`); a heap; `_exit` writes `canon-leon exit N` on a line and stops QEMU |
| `leon3.ld` | 64 MB of RAM at 0x40000000, the trap table first |
| `qemu.sh` | QEMU, `-M leon3_generic -m 64M`, on its own boot code, which enables the UART and jumps to the program; and the program's exit status from `_exit`'s line, QEMU's own being 0 whatever the program did |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, the link with the three above |
| `pins.txt` | the tests that do not pass, and why |

QEMU's LEON3 stops when a program traps with traps off (`ta 0`), which
`start.S` does at the end of a run. Each test is built at the four build
types of CMake: Debug (`-O0`), Release (`-O3`), RelWithDebInfo (`-O2`)
and MinSizeRel (`-Os`), with `CANON_LIFETIME_NO_ATOMICS` defined: LEON3
has no lock-free 64-bit atomic. Before the tests, a probe checks that
QEMU and `qemu.sh` carry a program's output and exit status, and prints
the processor's version, its FPU's, the byte order and the type sizes.

**The pins**, `pins.txt`: each line a test, the cores and build types it
holds for, and what the test does there (`not-built`, `fails N`, N the
lines of its output that begin with `FAIL`, or `times-out`), and why. A
test the pins do not name must pass. An outcome other than its pin's is
a difference, which fails the job unless the run is `--report-only`.

    python3 tools/leon/leon.py run leon3 [BUILD...] [--report-only]
    python3 tools/leon/leon.py check

`run` builds into `leon_out/`, run from the repository's root with the
toolchain on the `PATH`; `check` is `8 · Records'`. Locally, on Ubuntu
24.04: `qemu-system-sparc`, and the toolchain `build.sh` makes from
`binutils-source`, `gcc-13-source`, `newlib-source` and `gdb-source`
(with `libgmp-dev`, `libmpfr-dev`, `libmpc-dev`, `flex` and `bison`).

**Runs.** VERIFY-207's run 1, enforced: its pins measured before it with
the same toolchain and QEMU. The predictions and their scores are in
`docs/deviations.md`.
