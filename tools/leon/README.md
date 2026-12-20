# The tests on SPARC, LEON3 and ERC32: `leon`

LEON3 is the processor of Europe's spacecraft: SPARC V8, 32-bit,
big-endian, with register windows, and a trap on any unaligned access.
ERC32, the one before it, is SPARC V7, which has no multiply or divide
instructions. The job `leon` of `2 · Platforms` runs the tests on QEMU's
model of LEON3, `leon3_generic` (VERIFY-207), and on GDB's simulator of
ERC32, SIS (VERIFY-208). No package ships a compiler for SPARC on bare
metal, but Ubuntu ships the sources of one: `tools/renesas/build.sh`
builds binutils 2.42, GCC 13.3.0 (C), newlib 4.4.0 and GDB 15.1's
simulator for `sparc-elf` from the release tarballs of Ubuntu's
`binutils-source`, `gcc-13-source`, `newlib-source` and `gdb-source`, as
it builds the Renesas cores' and PowerPC's: the author's choice of
2026-12-08, in place of the LEON vendor's toolchain. Each test of
`CMakeLists.txt` is built with it and run at each core, and passes when
it exits with status 0.

| core | flags | run on |
|------|-------|--------|
| `leon3` | `-mcpu=leon3`: SPARC V8, the FPU (hard float), CASA | QEMU, `qemu-system-sparc -M leon3_generic`, through `qemu.sh` |
| `erc32` | `-mcpu=v7`: SPARC V7, the FPU (hard float); the support files built with `-DCANON_ERC32` | SIS, `sparc-elf-run`, which the toolchain's build gives, through `sis.sh` |

| file | what |
|------|------|
| `start.S` | the trap table: the window overflow and underflow traps, which the register windows need; `ta 3`'s flush of the windows, which newlib's `setjmp` uses; any other trap ends the run, its type and PC on the UART, with exit status 70. Then the set-up: at ERC32 first the MEC's, as a boot PROM's (the watchdog off, 4 MB of RAM); interrupts masked, the FPU on, the windows counted (8), CWP 0, the stack at the top of RAM |
| `sys.c` | newlib's system calls: the output to the UART (LEON3's first APBUART, ERC32's UART A), which the simulator carries to its standard output; no input and no file system (a file cannot be opened: `ENOSYS`); a heap; `_exit` writes `canon-leon exit N` on a line and stops the run |
| `leon3.ld` | LEON3's memory: 64 MB of RAM at 0x40000000, the trap table first |
| `erc32.ld` | ERC32's: 4 MB of RAM at 0x02000000, the trap table first |
| `qemu.sh` | QEMU, `-M leon3_generic -m 64M`, on its own boot code, which enables the UART and jumps to the program; and the program's exit status from `_exit`'s line, QEMU's own being 0 whatever the program did |
| `sis.sh` | SIS, `-dumbio`, told by a batch file to `go` to 0x02000000, the trap table's reset entry, as a boot PROM would jump; and the exit status the same way, SIS's own being 0 |
| `bsp_exit.c` | with `--bsp`, wrapped round BCC2's `_exit` (`-Wl,--wrap=_exit`): the exit status as `sys.c`'s line, then BCC2's `_exit` (VERIFY-272) |
| `bsp_fpu.c` | with `--bsp`, BCC2's start-up hook `__bcc_init70`: the PSR's EF set, the FPU on before `main`; QEMU's boot code starts a program with it off, and BCC2's start-up keeps it so (VERIFY-273 to VERIFY-275) |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, the link `leon.py` gives (`CANON_LEON_LINK`), the core's script to run a test |
| `pins.txt` | the tests that do not pass, and why |

A program ends with traps off and `ta 0`, which QEMU's LEON3 takes as a
request to shut down and at which SIS stops. Each test is built at the
four build types of CMake: Debug (`-O0`), Release (`-O3`),
RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`), with
`CANON_LIFETIME_NO_ATOMICS` defined: neither core has a lock-free 64-bit
atomic. Before the tests, a probe checks that the simulator and its
script carry a program's output and exit status, and prints the
processor's version, its FPU's, SDIV's quotient of 10 by -2 at LEON3,
the byte order and the type sizes.

**The pins**, `pins.txt`: each line a test, the toolchains (`all`,
`ubuntu`, `bcc-2.3.1`), the cores (`all`, `leon3`, `erc32`) and build
types it holds for, and what the test does there (`not-built`, `fails
N`, N the lines of its output that begin with `FAIL`, or `times-out`),
and why. A test the pins do not name must pass. An outcome other than
its pin's is a difference, which fails the job unless the run is
`--report-only`.

    python3 tools/leon/leon.py run leon3|erc32 [BUILD...] [--toolchain ubuntu|bcc-2.3.1] [--bsp] [--report-only]
    python3 tools/leon/leon.py check

`run` builds into `leon_out/`, run from the repository's root with the
toolchain on the `PATH`; `check` is `8 · Records'`. The toolchain is
`ubuntu`, the one above, unless `--toolchain` names `bcc-2.3.1`,
Gaisler's BCC2 2.3.1, GCC 13.2.1 and newlib 4.4.0, its tools under these
names, its own board support package unused: the `gaisler` job's run at
LEON3 (`tools/gaisler/`, VERIFY-270, held to its pins since VERIFY-271).
With `--bsp`, at LEON3 with `bcc-2.3.1` only, BCC2's board support
package `leon3` is used: its start files, trap table, system calls,
console and `_exit`, in place of `start.S`, `sys.c` and `leon3.ld`, and
`bsp_exit.c`'s line of the exit status before BCC2's `_exit`; held
against the same pins; `bsp_fpu.c` turns the FPU on, which QEMU's boot
code leaves off and BCC2's start-up keeps so (VERIFY-273, VERIFY-275).
Held to them in the `gaisler` job since VERIFY-275, VERIFY-274's run
having measured them.
The first line of the compiler's `--version` must be the toolchain's,
`(GCC) 13.3.0` or `(bcc-v2.3.1) 13.2.1`, or the run fails.
`CANON_LEON_TITLE`, when set, names the notices and the legs' lines in
place of `leon`, `gaisler bcc2` there; `CFLAGS`, which CMake reads, comes
before the core's flags in the tests' compiles. Locally, on Ubuntu
24.04: `qemu-system-sparc`, and the toolchain `build.sh` makes from
`binutils-source`, `gcc-13-source`, `newlib-source` and `gdb-source`
(with `libgmp-dev`, `libmpfr-dev`, `libmpc-dev`, `flex` and `bison`),
`sparc-elf-run` among it.

**Runs.** LEON3 from VERIFY-207's run 1 and ERC32 from VERIFY-208's,
enforced: each core's pins measured before it with the same toolchain
and simulator. LEON3 with BCC2 from VERIFY-271's run 1, on the outcomes
VERIFY-270's run measured; in BCC2's board support package from
VERIFY-275's run 1, on the outcomes VERIFY-274's run measured.
`saturating_test` at LEON3, with both toolchains and at every build type,
from VERIFY-312 to VERIFY-313, on VERIFY-311's run: QEMU 8.2.2's SDIV,
which divides by a negative divisor as if it were unsigned (as
`checked_test`'s at `-O0`), and into which GCC folded `saturating.h`'s
comparison of two negative `isize` operands' magnitudes. VERIFY-314's
header multiplies a 32-bit `isize` in `i64` and divides nothing, and its
pin is gone. The predictions and their scores are in
`docs/deviations.md`.
