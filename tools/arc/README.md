# The tests on bare-metal ARC: `arc-qemu`

`2 · Platforms`' `arc` job builds binutils 2.42, GCC 13.3.0 and newlib
4.4.0 for `arc-elf32` from Ubuntu's source packages
(`tools/renesas/build.sh`) and compiles the headers and the tests for the
ARCv2 EM, the HS and the ARC700 (VERIFY-106). Neither QEMU nor GDB
simulates ARC, so nothing ran them. The job `arc-qemu` runs them on
Synopsys's QEMU for ARC ('81, VERIFY-305), built from its source, with
the `arc` job's toolchain, through semihosting, which carries a test's
output, the host's files and its exit status. Each test of
`CMakeLists.txt` is built at each core with the `arc` job's flags, and
passes when it exits with status 0.

| core | flags | run on |
|------|-------|--------|
| `em4` | `-mcpu=em4`, `CANON_LIFETIME_NO_ATOMICS` | `qemu-system-arc -M arc-sim -cpu arcem` |
| `hs38` | `-mcpu=hs38`, `CANON_LIFETIME_NO_ATOMICS` | `qemu-system-arc -M arc-sim -cpu archs` |

| file | what |
|------|------|
| `build-qemu.sh` | Synopsys's QEMU for ARC (github.com/foss-for-synopsys-dwc-arc-processors/qemu, QEMU 7.0.0 with an ARC port, under the GPL), fetched at the commit the job names, the head of its `arc-2026.03` branch, and built for `arc-softmmu` only, with Ubuntu's meson and libfdt; kept in the Actions cache |
| `qemu.sh` | QEMU's `arc-sim` machine with the core's CPU: the ELF loaded at its addresses, in 64 MB of RAM from 0, and started at its entry; semihosting on |
| `exit.c` | a test's end: nSIM's exit system call after a line of its own, in place of libgloss's `_exit`, which halts the CPU, a halt that QEMU ends with status 0 (VERIFY-306); `abort()` ends with 134 |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, the link and the emulator, which `arc.py` gives it |
| `arc.py` | the run: a probe, then the tests at the four build types, each outcome held against `pins.txt` |
| `pins.txt` | the tests that do not pass, and why: 3 lines (VERIFY-307; contract_test's went with VERIFY-415) |

The link is newlib's system calls for Synopsys's nSIM (`nsim.specs`),
which the `arc-sim` machine carries through semihosting, 16 MB of heap
and 1 MB of stack after the data, in place of the linker script's 20 KB
and 64 KB, and `exit.c` (`-Wl,--wrap=_exit`, `-Wl,--wrap=_kill`).
libgloss's `_exit` halts the CPU, and QEMU ends a halt, a fault's too,
with status 0: VERIFY-305's probe returned 3, and QEMU exited with 0.
`exit.c` ends a test with nSIM's exit system call after the line
`canon-arc: exit`, so that QEMU exits with the test's status; status 0
without that line is a halt, counted as `halts`, never as a pass.

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that QEMU carries a program's output and exit
status, and prints the core's family as the compiler has it, the type
sizes, an unaligned load's result, a double's division, a 64-bit product,
and whether a file written through semihosting reads back and is
removed (QEMU's semihosting has no unlink: it is not); and three controls,
a program that halts the CPU, which must halt, one that calls
`abort()`, which must end with 134, and one that writes twenty lines on its
standard error, which must pass: `exit.c`'s line is looked for in all that a
test prints, not in the last lines that a report keeps (VERIFY-415).

**The pins**, `pins.txt`: each line a test, the cores (`all`, `em4`,
`hs38`) and the build types it holds for, and what the test does there
(`not-built`, `fails N`, N the lines of its output that begin with
`FAIL`, or `fails N-M`, any count in that range, 0 a pass, `halts`, or
`times-out`). A test no line names must pass. They
are VERIFY-306's outcomes, and since VERIFY-307 an outcome other than
its pin's fails the run (`arc.py`'s `ENFORCE`): 60 of 63 pass at each core
and build type, and impl_defined_test and file_test are not built
(libgloss's nSIM system calls have no `_link`, of which newlib makes
`rename`), nor is stopwatch_test (no `clock_gettime`). `8 · Records` checks the pins
(`arc.py check`).

    python3 tools/arc/arc.py run em4 [BUILD...] [--report-only]
    python3 tools/arc/arc.py check
