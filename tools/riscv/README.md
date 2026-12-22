# The tests on bare-metal RISC-V: `riscv`

`2 · Platforms`' `embedded` job compiles the headers and the tests for
RISC-V on bare metal, 32-bit and 64-bit, with Ubuntu's
`riscv64-unknown-elf-gcc` and picolibc; the job `riscv` runs them, on
QEMU's `virt` machine, through semihosting, which carries a test's
output, the host's files and its exit status (VERIFY-211); and the job
`gaisler` runs them with Gaisler's NCC for NOEL-V, as pinned
(VERIFY-276, VERIFY-277, below). Each test of `CMakeLists.txt` is built at each core
with the embedded job's flags, and passes when it exits with status 0.

| core | flags | run on |
|------|-------|--------|
| `rv32` | `-march=rv32imac -mabi=ilp32`, `CANON_LIFETIME_NO_ATOMICS` (no lock-free 64-bit atomic) | `qemu-system-riscv32 -M virt` |
| `rv64` | `-march=rv64imac -mabi=lp64 -mcmodel=medany` | `qemu-system-riscv64 -M virt` |

Both have the integer multiply and divide, the atomics and the compressed
instructions, and soft float; plain `char` is unsigned, and `long double`
is 16 bytes, IEEE's quadruple precision in software.

| file | what |
|------|------|
| `qemu.sh` | QEMU's `virt` machine, no firmware (`-bios none`): the ELF loaded at its load addresses, in 64 MB of RAM from 0x80000000, and started at 0x80000000, picolibc's semihosting start, or `start.S`'s; no network card |
| `toolchain.cmake` | CMake's toolchain file: the core's flags and link, which `riscv.py` gives it; with Ubuntu's toolchain, picolibc's specs, its semihosting start file and library, and its linker script with its memory in that RAM |
| `start.S` | with NCC, the start: misa read, every trap to `sys.c`'s report and exit status 70, gp and the stack; at rv32 in machine mode, at rv64 in supervisor mode, Sv39 mapping the program's addresses from 0x40000000 onto the RAM; and the semihosting call |
| `sys.c` | with NCC, newlib's system calls through semihosting: the output, the host's files, a position kept for each, `rename` the host's, the clock, a heap, `_exit`'s status |
| `rv32.ld`, `rv64.ld` | with NCC, the memory: at rv32 the program from 0x80000000; at rv64 linked from 0x40000000 and loaded from 0x80000000 |
| `pins.txt` | the tests that do not pass, and why |

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that QEMU carries a program's output and exit
status, and prints the width, the machine's ISA register (`misa`) as
QEMU has it, the type sizes, an unaligned load's result, and whether a
file written through semihosting reads back and is removed.

**The pins**, `pins.txt`: each line a test, the toolchains (`all`,
`ubuntu`, `ncc-1.0.11`), the cores (`all`, `rv32`, `rv64`) and the build
types it holds for, and what the test does there (`not-built`, `fails
N`, N the lines of its output that begin with `FAIL`, or `times-out`),
and why. A test the pins do not name must pass. An outcome other than
its pin's is a difference, which fails the job unless the run is
`--report-only`.

    python3 tools/riscv/riscv.py run rv32|rv64 [BUILD...] [--toolchain T] [--report-only]
    python3 tools/riscv/riscv.py check

`run` builds into `riscv_out/`, run from the repository's root; locally,
on Ubuntu 24.04: `gcc-riscv64-unknown-elf`, `picolibc-riscv64-unknown-elf`
and `qemu-system-misc`. `check` is `8 · Records'`. The first line of the
compiler's `--version` must be the toolchain's: `ubuntu`, the default,
GCC 13.2.0, or `ncc-1.0.11`. `20 · ThreadX`'s `adapter-riscv` links its
programs with `riscv.py`'s `LINK` and runs them by `qemu.sh`, as the tests
here are with Ubuntu's toolchain (VERIFY-326, `tools/threadx/`).

**NCC, Gaisler's toolchain for NOEL-V.** NOEL-V is Frontgrade Gaisler's
RISC-V processor, LEON's successor, and NCC 1.0.11 its bare-metal
toolchain: GCC 10.2.0 and newlib 3.3.0, `riscv-gaisler-elf-gcc`, RV32
and RV64. `2 · Platforms`' job `gaisler` fetches it (`tools/gaisler/`)
and runs `riscv.py --toolchain ncc-1.0.11` at both cores, a step each,
with NCC's tools under the names above (VERIFY-276, VERIFY-277): NCC's
GCC and newlib, with the same flags, and the files above in place of
NCC's board support package, whose peripherals no machine of QEMU's has:
newlib's system calls through the same semihosting, `sys.c`, its start,
`start.S`, and its memory, `rv32.ld` or `rv64.ld`. NCC's driver links
that package's library, `libbcc`, of its own accord, `-nostartfiles`
leaving it in: `sys.c`'s system calls come before it. NCC links a program
at 0, in NOEL-V's reference designs (Gaisler's NOEL-XCKU-EX quick-start
guide), and NCC 1.0.4's 64-bit libraries were compiled for addresses
below 2 GB, GCC's default model, `medlow`, which makes an address with
`lui`, sign-extended: they could not be linked at 0x80000000 (a user's
report on GRLIB's forum, 2024). The `virt` machine's RAM is above 2 GB:
so at rv64 `start.S` maps the program's addresses, from 0x40000000, onto
the RAM with one page of Sv39, and runs it in supervisor mode, every trap
left to machine mode. NCC 1.0.11's `libc.a` makes no address with `lui`,
at either width (VERIFY-276's run, the facts line counting its
`R_RISCV_HI20` relocations), and would link at 0x80000000; the run is
kept as it ran (VERIFY-277). At rv32, where `lui` reaches every address,
the program runs in machine mode from 0x80000000. The probe's misa is
`start.S`'s, read in machine mode. The outcomes are held to
`pins.txt`'s lines for `ncc-1.0.11` and for `all`: every test passes but
`stopwatch_test`, not built, at both cores and the four build types.

**Runs.** From VERIFY-211's run 1, enforced: the pins measured before it
with the same packages. NCC's from VERIFY-276's run, enforced since
VERIFY-277. The predictions and their scores are in
`docs/deviations.md`.
