# The tests on bare-metal RISC-V: `riscv`

`2 · Platforms`' `embedded` job compiles the headers and the tests for
RISC-V on bare metal, 32-bit and 64-bit, with Ubuntu's
`riscv64-unknown-elf-gcc` and picolibc; the job `riscv` runs them, on
QEMU's `virt` machine, through semihosting, which carries a test's
output, the host's files and its exit status (VERIFY-211). Each test of
`CMakeLists.txt` is built at each core with the embedded job's flags, and
passes when it exits with status 0.

| core | flags | run on |
|------|-------|--------|
| `rv32` | `-march=rv32imac -mabi=ilp32`, `CANON_LIFETIME_NO_ATOMICS` (no lock-free 64-bit atomic) | `qemu-system-riscv32 -M virt` |
| `rv64` | `-march=rv64imac -mabi=lp64 -mcmodel=medany` | `qemu-system-riscv64 -M virt` |

Both have the integer multiply and divide, the atomics and the compressed
instructions, and soft float; plain `char` is unsigned, and `long double`
is 16 bytes, IEEE's quadruple precision in software.

| file | what |
|------|------|
| `qemu.sh` | QEMU's `virt` machine, no firmware (`-bios none`): the ELF loaded where it is linked, in 64 MB of RAM from 0x80000000, and started at its entry, picolibc's semihosting start; no network card |
| `toolchain.cmake` | CMake's toolchain file: the core's flags, picolibc's specs, its semihosting start file and library, and its linker script with its memory in that RAM |
| `pins.txt` | the tests that do not pass, and why |

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that QEMU carries a program's output and exit
status, and prints the width, the machine's ISA register (`misa`) as
QEMU has it, the type sizes, an unaligned load's result, and whether a
file written through semihosting reads back and is removed.

**The pins**, `pins.txt`: each line a test, the cores (`all`, `rv32`,
`rv64`) and build types it holds for, and what the test does there
(`not-built`, `fails N`, N the lines of its output that begin with
`FAIL`, or `times-out`), and why. A test the pins do not name must pass.
An outcome other than its pin's is a difference, which fails the job
unless the run is `--report-only`.

    python3 tools/riscv/riscv.py run rv32|rv64 [BUILD...] [--report-only]
    python3 tools/riscv/riscv.py check

`run` builds into `riscv_out/`, run from the repository's root; locally,
on Ubuntu 24.04: `gcc-riscv64-unknown-elf`, `picolibc-riscv64-unknown-elf`
and `qemu-system-misc`. `check` is `8 · Records'`.

**Runs.** From VERIFY-211's run 1, enforced: the pins measured before it
with the same packages. The predictions and their scores are in
`docs/deviations.md`.
