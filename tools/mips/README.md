# The tests on MIPS, the M4K and the R3000: `mips`

PIC32MX, Microchip's 32-bit microcontrollers, have MIPS's M4K as their
core: MIPS32 release 2, little-endian, without an FPU. Mongoose-V,
Synova's radiation-hardened processor of spacecraft (EO-1, New Horizons),
has the R3000's instruction set, MIPS I, with the R3010's FPU. The job
`mips` of `2 · Platforms` runs the tests on QEMU's `malta` board, with a
CPU of each kind (VERIFY-209). No package ships a compiler for MIPS on
bare metal, but Ubuntu ships the sources of one: `tools/renesas/build.sh`
builds binutils 2.42, GCC 13.3.0 (C) and newlib 4.4.0 for `mips-elf` from
the release tarballs of Ubuntu's `binutils-source`, `gcc-13-source`,
`newlib-source` and `gdb-source`, as it builds SPARC's: the author's
choice of 2026-12-08, in place of Microchip's XC32. Its multilibs, both
byte orders with and without the FPU, serve both cores. Each test of
`CMakeLists.txt` is built with it and run at each core, and passes when
it exits with status 0.

| core | flags | run on |
|------|-------|--------|
| `m4k` | `-march=m4k -EL -msoft-float`: MIPS32 release 2, little-endian, no FPU; newlib's `soft-float/el` | `qemu-system-mipsel -M malta -cpu 4KEm`: the M4K's kin, MIPS32 release 2 with MIPS16e, a fixed mapping and no FPU |
| `r3000` | `-march=r3000 -EB`: MIPS I, big-endian, the FPU; newlib's `.` | `qemu-system-mips -M malta -cpu 24Kf`: MIPS32 release 2 with an FPU, which runs MIPS I's code; QEMU has no R3000 |

| file | what |
|------|------|
| `start.S` | the set-up: Status (kernel mode, interrupts off, the vectors in RAM, the FPU on at `r3000`), the general exception's vector at 0x80000180, `$gp`, the stack at the top of RAM |
| `sys.c` | newlib's system calls through QEMU's semihosting, MIPS's UHI: the output, the host's files where the test runs, the exit status; no `link` (QEMU 8.2's UHI has none), and so no `rename`; a heap; any exception ends the run, its code, EPC and address on the output, with exit status 70 |
| `mips.ld` | the program at 0x80100000, above QEMU's boot environment at 0x2000; the stack at the top of 64 MB of RAM |
| `qemu.sh` | QEMU, `-M malta -m 64M`, the program as its kernel, which QEMU's boot code jumps to, semihosting on, and no network card or VGA, whose ROMs, in packages apt only recommends, the job does not install; QEMU's exit status is the program's |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, the link with the support files, `qemu.sh` with the core's QEMU and CPU to run a test |
| `pins.txt` | the tests that do not pass, and why |

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`), with
`CANON_LIFETIME_NO_ATOMICS` defined: neither core has a lock-free 64-bit
atomic. Before the tests, a probe checks that QEMU and `qemu.sh` carry a
program's output and exit status, and prints the processor's identity
(PRId), its MIPS32 release, MMU, FPU and MIPS16, the byte order, the type
sizes, and whether a file written through semihosting reads back.

**The pins**, `pins.txt`: each line a test, the cores (`all`, `m4k`,
`r3000`) and build types it holds for, and what the test does there
(`not-built`, `fails N`, N the lines of its output that begin with
`FAIL`, or `times-out`), and why. A test the pins do not name must pass.
An outcome other than its pin's is a difference, which fails the job
unless the run is `--report-only`.

    python3 tools/mips/mips.py run m4k|r3000 [BUILD...] [--report-only]
    python3 tools/mips/mips.py check

`run` builds into `mips_out/`, run from the repository's root with the
toolchain on the `PATH`; `check` is `8 · Records'`. Locally, on Ubuntu
24.04: `qemu-system-mips`, and the toolchain `build.sh` makes from
`binutils-source`, `gcc-13-source`, `newlib-source` and `gdb-source`
(with `libgmp-dev`, `libmpfr-dev`, `libmpc-dev`, `flex` and `bison`).

**Runs.** From VERIFY-209's run 1, enforced: the pins measured before it
with the same toolchain and QEMU. The predictions and their scores are in
`docs/deviations.md`.
