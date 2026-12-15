# Gaisler's own toolchains: `gaisler`

Frontgrade Gaisler designs LEON, the SPARC processor of Europe's
spacecraft, and NOEL-V, its RISC-V processor, and ships a free
bare-metal toolchain for each: BCC2 for LEON, GCC with newlib and
Gaisler's board support packages, and NCC for NOEL-V. The `leon` job
tests LEON3 with a toolchain built from Ubuntu's sources instead
(VERIFY-207, the author's choice then, in place of the vendor's), and
the `riscv` job RISC-V with Ubuntu's own. '59 asks for the vendor's too.
`2 · Platforms`' job `gaisler` fetches both and measures them
(VERIFY-270), runs the LEON3 tests with BCC2, held to their pins
(VERIFY-271), runs them in BCC2's own board support package, held to
the same pins (VERIFY-274, enforced since VERIFY-275), and runs the
RISC-V tests with NCC, held to their pins (VERIFY-276, enforced since
VERIFY-277).

| archive | from | what |
|---------|------|------|
| `bcc-2.3.1-gcc-sparc-linux64.tar.xz` | `download.gaisler.com/anonftp/bcc2/bin/` | BCC2 2.3.1 (2024): GCC 13.2.1 and newlib 4.4.0 for LEON2 to LEON5, `sparc-gaisler-elf-gcc`, its eight board support packages chosen with `-qbsp=` (`leon3` by default) |
| `ncc-1.0.11-gcc-linux64.tar.xz` | `download.gaisler.com/products/ncc/bin/` | NCC 1.0.11 (2026): GCC 10.2.0 and newlib 3.3.0 for NOEL-V, bare metal, `riscv-gaisler-elf-gcc`, RV32 and RV64, RV64 by default |

**`fetch.sh URL SHA256 CACHE DEST`** fetches an archive and the `.md5`
file Gaisler publishes beside it into CACHE, unless CACHE holds both
(the job's Actions cache, kept by the two digests the job pins); checks
the archive against that MD5 and against SHA256, the digest the job
pins, VERIFY-270's run's measure; prints its size and digests, and a
notice of them; and unpacks it into DEST, nothing in it run before both
checks. Gaisler publishes no other digest, and its `.md5` comes from the
same server: it guards against a damaged transfer, and the pinned
SHA-256 against an archive changed under its name. Gaisler's server is
not reachable from where the records are written: VERIFY-270's run
measured the archives first.

**`probe.sh DIR`**, for each compiler driver in a `bin/` under DIR: its
version, target and multilibs; its board support packages; the type
sizes, the byte order, newlib's version and whether a 64-bit atomic is
lock-free, from its predefined macros; and a program that prints a line
and returns 3, built at its default board support package. A SPARC one
runs on QEMU's `leon3_generic`, the machine the `leon` job's tests run
on, for at most 30 seconds: whether its line came out, and whether QEMU
stopped by itself. A NOEL-V one is built only: no machine of QEMU's has
NOEL-V's peripherals. A notice for each, report only. It fails only
when DIR holds no compiler.

**The tests with BCC2.** The job then runs `tools/leon/leon.py run leon3
--toolchain bcc-2.3.1` with BCC2's tools under the names `leon.py` uses
(`sparc-elf-gcc` and the rest, links to BCC2's `sparc-gaisler-elf-*`):
BCC2's GCC and newlib, with `tools/leon/`'s start file, system calls and
linker script in place of BCC2's board support package, on QEMU's
`leon3_generic`, its notices titled `gaisler bcc2` (`CANON_LEON_TITLE`).
Its outcomes are held against `tools/leon/pins.txt`'s lines for
`bcc-2.3.1`, VERIFY-270's run's, enforced since VERIFY-271: the `leon`
job's but for two tests. `hashmap_test` passes, BCC2's newlib having
long long in its printf (`_WANT_IO_LONG_LONG`); and `option_test` fails
at RelWithDebInfo and MinSizeRel, GCC 13.2's wrong code, BCC2's GCC
being 13.2.1, which `-fno-ipa-sra` removes, as on Cortex-R and RISC-V
(VERIFY-271's run).

**BCC2's own board support package.** Then, whatever the run above
gave, the job runs the tests again with `leon.py --bsp`: BCC2's own
start files, trap table, system calls, console and `_exit`, its board support package
`leon3`, in place of `tools/leon/`'s start file, system calls and
linker script, as a program built with BCC2 runs; held against the
same pins, enforced since VERIFY-275, VERIFY-274's run having measured
them, its notices titled `gaisler bcc2 bsp`. On QEMU's LEON3 the
program starts with the FPU off: QEMU's boot code for `-kernel` jumps
to it with the PSR's EF clear, and BCC2's start-up keeps EF as it finds
it. It reads `%asr17` for the register windows and the processor's
number and writes it to clear single-vector trapping, but does not read
its FPU field, which QEMU leaves 0, "no FPU", though it models one
(VERIFY-275's disassembly of `__bcc_trap_reset_mvt` and
`__bcc_get_leon_info`). The first FPU instruction, in a test or in
`printf`'s code for a number, then takes a trap that BCC2's trap table
stops the run on, silently (VERIFY-272, VERIFY-273: QEMU's log of the
traps of six small programs). So `tools/leon/bsp_fpu.c` turns the FPU
on in BCC2's last start-up hook, `__bcc_init70`, and
`tools/leon/bsp_exit.c`, wrapped round BCC2's `_exit`, writes the exit
status on a line, QEMU's own being 0 (VERIFY-274).

**The tests with NCC.** Last, whatever the LEON3 runs gave, the job links
NCC's tools under the names `tools/riscv/riscv.py` uses
(`riscv64-unknown-elf-gcc` and the rest, links to NCC's
`riscv-gaisler-elf-*`), the log showing what NCC's driver links of its
own accord, its `startfile`, `endfile`, `lib` and `link` specs, its board
support package's library, `libbcc`, among them; and runs `riscv.py run
rv32 --toolchain ncc-1.0.11`, then `rv64`, a step each, whatever rv32's
gave: NCC's GCC and newlib, at the `riscv` job's two cores and flags, on
QEMU's `virt` machine, with `tools/riscv/`'s start file, system calls
through semihosting and linker scripts in place of NCC's board support
package, whose peripherals no machine of QEMU's has; at rv64 in
supervisor mode, linked below 2 GB and mapped onto QEMU's RAM, above, by
a page of Sv39 (`tools/riscv/README.md`). Their notices are titled
`gaisler ncc`, five a step, GitHub keeping ten notices a step. Their
outcomes are held to `tools/riscv/pins.txt`'s lines for `ncc-1.0.11`,
VERIFY-276's run's, enforced since VERIFY-277: every test passes but
`stopwatch_test`, not built.

The job fails when a fetch or a digest does, when no compiler is found,
when a LEON3 test with BCC2, with `tools/leon/`'s files or in BCC2's
board support package, does other than its pin, or when a RISC-V test
with NCC does. Here, the scripts can be run on toolchains unpacked by
hand:

    sh tools/gaisler/fetch.sh URL SHA256 ~/gaisler-archives /tmp/gaisler
    bash tools/gaisler/probe.sh /tmp/gaisler
