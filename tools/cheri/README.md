# CHERI-RISC-V, pure-capability, with CHERI Clang

The `cheri` job in `2 · Platforms` compiles every public header, as is and
with `CANON_NO_GNU_EXTENSIONS`, and every test, for CheriBSD on
CHERI-RISC-V under its pure-capability ABI, CheriABI, with CHERI Clang,
in Cambridge's CHERI SDK image. Nothing is linked or run yet
(VERIFY-297).

**CHERI.** CHERI extends an instruction set with capabilities: a pointer
that carries its bounds and permissions, and a tag, kept apart from
memory's data, that only a capability derived from a valid one keeps.
Under the pure-capability ABI every pointer is one, 128 bits on 64-bit
RISC-V, and `uintptr_t` is one too; `size_t` and `ptrdiff_t` stay
addresses' 64 bits. An integer converted to a pointer has no tag, and
using it faults. Canon-C does not support such targets
(`docs/implementation-defined.md`, sections 3 and 4): it converts
pointers to addresses and back, `ptr_align_up` and `ptr_align_down` among
them, and wants `uintptr_t` as wide as `size_t`. The to-do list's '29
asks for CHERI as the strictest test of `ptr.h`, of alignment and of code
that depends on provenance.

**The image.** Cambridge's CTSRD group publishes, on Docker Hub,
`ctsrd/cheribsd-sdk-qemu-riscv64-purecap`: CHERI's LLVM, to cross-compile,
and a CheriBSD VM for pure-capability CHERI-RISC-V, ready to run under
QEMU-CHERI, with `cheribuild` to start it (Cambridge's CHERI FAQ). The
job pulls its build 397, of 2026-12-14, by its digest,
`sha256:8456b8a58230c1c92776b4d6814b08478a3038587f1e6095c0f9a9c30aab4cfa`,
2425461198 bytes compressed, for `linux/amd64`. Nothing of it runs here,
by the author's rule: CI measures first.

**The compiler.** `in-image.sh` runs in the image: it finds CHERI Clang
at `/opt/cheri/output/sdk/bin/clang` and the first directory for
`riscv64-purecap` there that holds `usr/include/stdint.h`, the SDK's
sysroot or CheriBSD's root file system, prints them and what the image
holds, and runs the probe or the check. `cc` gives CHERI Clang the flags
Cambridge's CHERI exercises give it for CheriABI ("Cross compilation and
execution"): `-target riscv64-unknown-freebsd --sysroot=<sysroot>
-march=rv64gcxcheri -mabi=l64pc128d -mno-relax`.

**The targets**: `cc` as is, and `cc -Wcheri`, with CHERI Clang's
warnings about capabilities that its defaults leave out.

**The checks.** `probe.sh` reports what the compiler is: its version, and
at each target the type sizes and types and the byte order, from the
macros CHERI Clang predefines (`-dM -E`, at `-std=c99`), whether plain
`char` is signed, the size of `uintptr_t`, found by compiling, the macros
that name the compiler, the C standard and CHERI, whether a unit compiles
at the check's three levels and under the project's warning flags,
whether an address converted back to a pointer,
`(void *)(uintptr_t)(size_t)(uintptr_t)p`, as `ptr_align_up` converts
one, compiles under them, and the instructions CHERI Clang gives `x + 1`
at `-O2`. With `PINS`, its output must be that file's, line for line.
`tools/embedded_compile_check.sh` then compiles each unit at the three
levels for each target.

**Runs.** VERIFY-297's run 1 measured, reported only: CHERI Clang 17.0.0
and CheriBSD's root file system as the sysroot; and 95 of the 229 units
failed at each target and level, the same with `-Wcheri`, all at
`-Wcheri-provenance`: the 94 that include `core/memory.h`, at
`mem_get_alignment`'s `addr & (~addr + (uintptr_t)1)`, and `ptr_test.c`,
at its checks of the tag masks, each an expression on two `uintptr_t`
values whose provenance CHERI Clang cannot tell. VERIFY-298 computes both
on `usize`, the address, which gives the same results where `uintptr_t`
is as wide; since then a failed compile fails the job, and the probe must
be as pinned (`probe.pinned`, its run 1's output). VERIFY-298's run 2,
every unit past CHERI Clang's checks of its source, found 27 units a
target and level failing where it generates code, at
`-Wcheri-provenance-pedantic`: one `uintptr_t` subtracted from another,
in `mem_regions_overlap`, `ptr_range_in_range`, `CANON_PTR_TAG_MASK` and
`DEFINE_DYNVEC`'s extend. VERIFY-299 subtracts those as `usize`. Run in
CheriBSD under the image's QEMU-CHERI, the tests show what compiles and
still faults: `cheri-run` (VERIFY-300 to VERIFY-302) runs them there.

**Running in CheriBSD** (`cheri-run`, VERIFY-300, VERIFY-301). The job
starts the image as a container named `cheri`, the repository mounted at
the path it has on the runner, so that a path means the same file on both
sides. `run-tests.sh` configures and builds the tests with CMake, on the
runner, for riscv64 FreeBSD: its compiler is `cc-docker`, which runs `cc`
in the container, in the directory CMake runs it from, as root, and it
links with LLD (`-fuse-ld=lld`). As root since VERIFY-301: CMake makes the
directory it compiles each check's program in mode 700, whatever the
umask, and the image's user, `cheri`, not the runner's, cannot read it;
VERIFY-300's run 1 stopped there, at CMake's check of the compiler. The
tests CTest lists, each built, go into an archive with their list and
`run-in-vm.sh`, which Python's HTTP server, in the container, serves.
`vm.py` boots the image's CheriBSD under a pseudo-terminal: since
VERIFY-301 with the QEMU command that `cheribuild.py run-riscv64-purecap`,
the command Cambridge's CHERI FAQ gives, prints with `--pretend`, not
with cheribuild itself, whose check of what it depends on stops at a
program the image lacks, `pkg-config`; without the SMB and 9p shares and
the SSH forward, and with the disk image read only (`snapshot=on`). It
waits for the login prompt; logs in as root, as the FAQ says; prints
`uname -a`; fetches the archive from 10.0.2.2, the container as QEMU's
user network shows it, trying up to six times; and runs `run-in-vm.sh`,
which runs each test for at most 300 s and prints its status, and up to 8
lines of each failed test's output. Each step says how far it got.
Enforced since VERIFY-302: a test not built, CheriBSD not booting, the
tests not fetched, a test failing or the run not ending fails the job.
VERIFY-300's run 1 built nothing. VERIFY-301's run 2 ran the 61 tests, 58
passing; `types_test`, `impl_defined_test` and `str_view_test` failed at
their own checks of sizes, a pointer of 2, 4 or 8 bytes, `uintptr_t` as
wide as `usize`, and a view of a pointer and a length unpadded, which
VERIFY-302 teaches CheriABI's.

**A pointer made from an address** has no tag under CheriABI, and using
it faults. `ptr_align_up` and `ptr_align_down` made theirs so, through
`uintptr_t` from the rounded address, and the tests only compared what
they returned; since VERIFY-302 they round the pointer itself there, with
Clang's `__builtin_align_up` and `__builtin_align_down`, as CHERI's C/C++
Programming Guide advises, and `impl_defined_test`'s `address_to_pointer`
writes through what they return. No other function of Canon-C converts
an address back to a pointer.
