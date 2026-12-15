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
(VERIFY-271), and measures what ends a program in BCC2's own board
support package on QEMU, report only (VERIFY-273).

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

**BCC2's own board support package.** `leon.py --bsp` builds the tests
with BCC2's own start files, trap table, system calls, console and
`_exit`, its board support package `leon3`, in place of `tools/leon/`'s
start file, system calls and linker script, as a program built with
BCC2 runs; `tools/leon/bsp_exit.c`, wrapped round BCC2's `_exit`, writes
the exit status on a line, QEMU's own being 0. Its probe printed
nothing on QEMU's LEON3 (VERIFY-272), so it is not run while
**`bsp_diag.sh BIN OUT`** measures why, report only (VERIFY-273): six
small programs built with BCC2, VERIFY-270's program as built then,
a program and the PSR and `%asr17` as `leon.py --bsp` builds them,
`leon.py`'s probe so built, and the probe with `fpu_on.c` turning the
FPU on before `main`, by BCC2's start-up hook `__bcc_init70` or by a
constructor; each run on QEMU's `leon3_generic` with QEMU's log of the
traps it takes (`-d int`), summed up by `traps.py`, a notice each.

The job fails when a fetch or a digest does, when no compiler is found,
or when a LEON3 test with BCC2 and `tools/leon/`'s files does other than
its pin. Here, the scripts can be run on toolchains unpacked by hand,
from the repository's root:

    sh tools/gaisler/fetch.sh URL SHA256 ~/gaisler-archives /tmp/gaisler
    bash tools/gaisler/probe.sh /tmp/gaisler
    bash tools/gaisler/bsp_diag.sh /tmp/gaisler/sparc-bcc-2.3.1-gcc/bin /tmp/bsp-diag
