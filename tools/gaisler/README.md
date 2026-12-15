# Gaisler's own toolchains, probed: `gaisler`

Frontgrade Gaisler designs LEON, the SPARC processor of Europe's
spacecraft, and NOEL-V, its RISC-V processor, and ships a free
bare-metal toolchain for each: BCC2 for LEON, GCC with newlib and
Gaisler's board support packages, and NCC for NOEL-V. The `leon` job
tests LEON3 with a toolchain built from Ubuntu's sources instead
(VERIFY-207, the author's choice then, in place of the vendor's), and
the `riscv` job RISC-V with Ubuntu's own. '59 asks for the vendor's too.
`2 · Platforms`' job `gaisler` fetches both and measures them, report
only (VERIFY-270), so that what is enforced next is chosen on what they
are.

| archive | from | what |
|---------|------|------|
| `bcc-2.3.1-gcc-sparc-linux64.tar.xz` | `download.gaisler.com/anonftp/bcc2/bin/` | BCC2 2.3.1 (2024): GCC 13.2.1 and newlib 4.4.0 for LEON2 to LEON5, `sparc-gaisler-elf-gcc`, its board support packages chosen with `-qbsp=` (`leon3` by default) |
| `ncc-1.0.11-gcc-linux64.tar.xz` | `download.gaisler.com/products/ncc/bin/` | NCC 1.0.11 (2026): GCC and its C library for NOEL-V, bare metal, which the probe reads |

**`fetch.sh URL CACHE DEST`** fetches an archive and the `.md5` file
Gaisler publishes beside it into CACHE, unless CACHE holds both (the
job's Actions cache); checks the archive against that MD5; prints its
size, MD5 and SHA-256, and a notice of them; and unpacks it into DEST.
Gaisler publishes no other digest, and its `.md5` comes from the same
server: it guards against a damaged transfer, not a changed archive. The
SHA-256 a run prints is the one to pin. Gaisler's server is not reachable
from where the records are written, so the job's first run is the first
measure of the archives.

**`probe.sh DIR`**, for each compiler driver in a `bin/` under DIR: its
version, target and multilibs; its board support packages; the type
sizes, the byte order, newlib's version and whether a 64-bit atomic is
lock-free, from its predefined macros; and a program that prints a line
and returns 3, built at its default board support package. A SPARC one
runs on QEMU's `leon3_generic`, the machine the `leon` job's tests run
on, for at most 30 seconds: whether its line came out, and whether QEMU
stopped by itself. A NOEL-V one is built only: no machine of QEMU's has
NOEL-V's peripherals. A notice for each. It fails only when DIR holds no
compiler.

**The tests with BCC2.** The job then runs `tools/leon/leon.py run leon3
--report-only` with BCC2's tools under the names `leon.py` uses
(`sparc-elf-gcc` and the rest, links to BCC2's `sparc-gaisler-elf-*`):
BCC2's GCC and newlib, with `tools/leon/`'s start file, system calls and
linker script in place of BCC2's board support package, on QEMU's
`leon3_generic`, its outcomes held against `tools/leon/pins.txt` and
reported, not enforced, its notices titled `gaisler bcc2`
(`CANON_LEON_TITLE`).

The job fails only when a fetch or a digest does, or no compiler is
found. Here, the scripts can be run on toolchains unpacked by hand:

    sh tools/gaisler/fetch.sh URL ~/gaisler-archives /tmp/gaisler
    bash tools/gaisler/probe.sh /tmp/gaisler
