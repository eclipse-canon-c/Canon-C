# The tests on Cortex-M under QEMU: `cortex-m`

`2 · Platforms`' job `embedded` compiles the tests for Cortex-M0+ and
Cortex-M4, and since VERIFY-205 Armv8-M's Cortex-M33 and Cortex-M55
(`tools/embedded_compile_check.sh`); the job `cortex-m` runs them there
(VERIFY-089; Armv8-M since VERIFY-303), and on Cortex-M7 (VERIFY-206).
Each test of `CMakeLists.txt` is built with `arm-none-eabi-gcc`, with newlib or
picolibc, and run under `qemu-system-arm` through semihosting, which
carries its output and its exit status to the host. A test passes when it exits with status 0.

| CPU | flags | QEMU board |
|-----|-------|------------|
| `m0plus` | `-mcpu=cortex-m0plus -mthumb -mfloat-abi=soft` | `microbit`, whose Cortex-M0 runs the same Armv6-M code; its nRF51's SRAM and flash given 4 MB each |
| `m4` | `-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16` | `mps2-an386` |
| `m7` | `-mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-d16` | `mps2-an500`, which `compcert-bare` runs CompCert's code on; its memory where `mps2-an386` has it |
| `m33` | `-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=auto`, the `embedded` job's | `mps2-an505`, a Cortex-M33 with TrustZone, in its Secure state: the code in its 4 MB of SSRAM at 0x10000000, the data in 4 MB at 0x38000000 |
| `m55` | `-mcpu=cortex-m55 -mthumb -mfloat-abi=hard -mfpu=auto`, the `embedded` job's | `mps3-an547`, a Cortex-M55, in its Secure state: the code in its 512 KB ITCM at 0x10000000, the data in 4 MB of its DDR at 0x70000000 |

On each, enums are short and `int32_t` is `long`, which no hosted target
has. The Cortex-M0+ has no FPU, and Armv6-M faults on an unaligned
access, which QEMU models; the Cortex-M4's FPU is single precision, so
that a `double` is computed in software there too; the Cortex-M7's is
double precision, a `double` in hardware. The Cortex-M33 (Armv8-M
Mainline) has FPv5's single precision, as the Cortex-M4 has FPv4's; the
Cortex-M55 (Armv8.1-M Mainline) FPv5's double precision and MVE, Arm's
vector extension, integer and floating point, which GCC 13.2 uses in
three tests' code at Release and RelWithDebInfo (`vmov.i32` to a `q`
register: `arena_test`, `array_test`, `separate_compilation_test`).

The Armv8-M boards have TrustZone and start in their Secure state, where
the tests run, their code and data at the Secure aliases of the boards'
memory. Linked at the other boards' addresses, Non-secure aliases on
these, a program locks the CPU up at once ("Lockup: can't escalate 3 to
HardFault", QEMU says). `cortexm.py` gives the linker that memory:
`cortexm.ld`'s symbols `__canon_flash`, `__canon_flash_size`,
`__canon_ram` and `__canon_ram_size` with newlib, picolibc's own
`__flash`, `__flash_size`, `__ram` and `__ram_size` with picolibc. The
other boards take the defaults, as before.

Each CPU is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`), with
`CANON_LIFETIME_NO_ATOMICS` defined: no Cortex-M has the lock-free 64-bit
atomic that `CANON_LIFETIME_DEBUG`'s counter needs otherwise (the README's
bare-metal section). The script checks that the binaries are the CPU's,
from their ELF attributes, and names the C library and whether its printf
has C99's formats.

**The toolchains.** `ubuntu`: Ubuntu 24.04's packages, GCC 13.2 with
newlib and picolibc. `arm-15.3.rel2`: the Arm GNU Toolchain 15.3.Rel2,
its GCC and its newlib, on the `PATH` (`--toolchain`); the job fetches it
from Arm and checks its SHA-256 against the one pinned in the workflow.

picolibc's semihosting start file and linker script are used as they
are. newlib is linked with rdimon, its semihosting library, and with
`startup.c` and `cortexm.ld` in place of its start file, so that the
stack comes from the vector table, as at a Cortex-M's reset. `cortexm.ld`
keeps `.data` in flash, where QEMU loads it as a board's flash holds it,
and `startup.c` copies it to RAM before `main` (VERIFY-324): ThreadX's
programs for the NUCLEO-F446RE are linked with both, for its memory
(`tools/threadx/nucleo.py`). `startup.c`'s vector table takes a program's
own `PendSV_Handler` and `SysTick_Handler` where it has them, its fault
handler otherwise (VERIFY-325): ThreadX's programs give them, on every
core, the Cortex-M0 too, which has no VTOR to point at another table.

**The pins**, `pins.txt`: the tests that do not pass, each with the
toolchains, CPUs, C libraries and build types it holds for, what the test
does there (`not-built`, or `fails N`, N the lines of its output that
begin with `FAIL`, or `fails N-M`, any count in that range, 0 a pass), and why.
A range is for a test that a bug of the toolchain's breaks, GCC 13.2's wrong
code in `option_test`: at which build types it shows moves with what else the
test holds, and differs between C and C++, which `21 · C++` holds to these pins
too (VERIFY-387). A test the pins do not name must pass. An
outcome other than its pin's is a difference; with `ENFORCE` (in the
script) a difference fails the job, unless the run is `--report-only`.

    python3 tools/cortexm/cortexm.py run CPU LIBC [BUILD...] [--toolchain T] [--report-only]
    python3 tools/cortexm/cortexm.py check

`run` builds into `cortexm_out/`; `check` is `8 · Records`'. Locally,
on Ubuntu 24.04: `gcc-arm-none-eabi`, `libnewlib-arm-none-eabi`,
`picolibc-arm-none-eabi` and `qemu-system-arm`.

**Runs.** VERIFY-089's: run 1 report-only, its pins those it measured
before it ran; run 2 enforced for Ubuntu's toolchain, with
`CANON_LIFETIME_NO_ATOMICS`, and the Arm GNU Toolchain's first measure,
report-only; run 3 the Arm GNU Toolchain's legs enforced, pinned as run 2
measured them. VERIFY-091 took the library's `%zu` out, and with it the
pins of `diag_test` and `hashmap_test` with Ubuntu's newlib. VERIFY-206
added the Cortex-M7, its legs held from their first run to the pins the
other two CPUs hold: with Ubuntu's toolchain as measured before the run,
with the Arm GNU Toolchain's as predicted. VERIFY-303 added the
Cortex-M33 and the Cortex-M55 the same way. The predictions and their
scores are in `docs/deviations.md`.
