# PowerPC e200 with VLE, NXP's GCC: `e200`

The e200 cores of NXP's MPC5xxx microcontrollers run VLE, Power ISA's
encoding of 16- and 32-bit instructions, and Book E's 32-bit one too, but
the e200z0, which runs VLE alone. NXP's compiler for them is GCC:
`powerpc-eabivle-gcc` in S32 Design Studio for Power Architecture, GCC
4.9.4 with NXP's patches, under the GPL ("No license is required. That is
GCC.", an NXP employee on NXP's forum, 2022-02-17). `2 · Platforms`' job
`e200` builds it from NXP's sources and patches, and compiles Canon-C for
it (15b, VERIFY-283). Nothing is linked or run: neither QEMU nor GDB's
simulator has an e200, or runs VLE code.

**NXP's sources.** NXP publishes the sources of S32 Design Studio for
Power's GCC on its site, to a signed-in user: for 2017.R1,
`S32DS_PA_2017.R1_GCC.tar`, with NXP's build scripts (`build_gnu`, where
`build.sh s=F494 ELe200` builds this compiler), and for its Update 2,
`S32DS_PA_2017.R1_UP2_GCC.tar` (16 April 2018; as the author downloaded
it, SHA-256
`7c58b72e626a4b54672ffbd2bca0d4ccff237c41c1234219d1070b21c188be04`),
whose `ELe200` holds the release tarballs the job builds from and the 114
patches it applied (`patches_applied`). The author downloaded both on
2026-12-16; nothing of them is in this repository. A public copy of the
patches, [github.com/fpoussin/gcc-powerpc-eabivle](https://github.com/fpoussin/gcc-powerpc-eabivle)
(commit `8f54d350`, 2021-09-27), holds 114 too, each named with its place
in NXP's list of patches for these sources (its `sort_patches.sh` holds
that list, 2017.R1's, 104 entries in their order). Checked against UP2's
copies: 112 are UP2's byte for byte; the other two touch GCC's testsuite
alone: the copy's `gcc.rm_slow_tests_vle` has lost the carriage returns of
one Fortran test's lines, and its `gcc.rm_e500v2_loops_48`, unlike UP2's,
leaves one Fortran test in place.

**What `build.sh PREFIX` builds.** The three of NXP's sources the C
compiler needs, GCC 4.9.4, binutils 2.28 and newlib 2.2.0: fetched from
GNU's server and sourceware's, where NXP's own list of its sources
(`f-sources/F494-sources`, 2017.R1's) names GCC's and newlib's, each
tarball's SHA-256 that of UP2's copy (`sources.sha256`); the 77 patches
of the copy for them, at the pinned commit, each file's SHA-256 pinned
(`patches.sha256`), applied with `patch -p1` in the copy's order:
NXP's for the 74 that 2017.R1's list holds, then the three that UP2
added; binutils 11, GCC 57, newlib 9. Applied so to UP2's own tarballs
here, all apply but a hunk of the copy's `gcc.rm_slow_tests_vle`, its
deletion of `gfortran.dg/fmt_fw_d.f90`, whose lines have carriage returns
in GCC's tarball and not in the copy; `build.sh` takes a rejected hunk in
GCC's testsuite alone, and stops at any other. Built with NXP's options
for its `ELe200` job, from its build scripts, GCC's default core the
e200z0 (`--with-cpu=e200z0`), VLE alone and no floating-point unit; but C
only, one set of libraries, no LTO, sysroot, GDB or newlib-nano, and the
runner's GCC 13 compiling GCC's own C++ as C++98, as GCC 4.9 is written
(`build.sh`'s opening comment lists each option and each difference).
The job keeps the toolchain in the Actions cache, its key the hash of
`build.sh` and the two pins, saved only from a build that succeeded.

**The checks.** `probe.sh` reports what the compiler is: GCC's version
and target, binutils' and newlib's, the options GCC was configured with
and its multilibs; and at each target, the type sizes and types, the
byte order, the macros that name the core, VLE and the floating point
(`__PPCVLE__`, `__PPCE200Z4__`, `__NO_FPRS__` and the like), whether an
empty unit compiles at `-O0`, `-Os` and `-O2` and under the project's
warning flags, and the instructions GCC gives `x + 1` at `-O2`, VLE's or
Book E's. The paths of the build are written `<src>` and `<prefix>`.
With `PINS`, its output must be that file's, line for line: the job's
is `probe.pinned`, the runs' own, the same at each since run 1.
`tools/embedded_compile_check.sh` then compiles every public header, as
is and with `CANON_NO_GNU_EXTENSIONS`, and every test, at `-O0`, `-Os`
and `-O2`, for five targets: the e200z0, and the four variants NXP runs
GCC's testsuite at for the job, the e200z4 (`-mcpu=e200z4`) in VLE and
in Book E's encoding (`-mno-vle`), each without and with its
floating-point unit (`-mhard-float`). Each compile must pass, but the
three `compile.pinned` names, which must fail with the texts it gives
(`CANON_COMPILE_PINNED`).

**Runs.** VERIFY-283's run 1 measured: the toolchain built, in 4.2
minutes on the runner, and kept in the cache; the probe printed, not
pinned: ILP32, plain `char` unsigned, `double` and `long double` 64
bits, big-endian, VLE's `se_addi se_blr` for `x + 1` at the e200z0 and
the e200z4 and Book E's `addi blr` with `-mno-vle`; the compile check,
reported only (`CANON_COMPILE_REPORT_ONLY`): 92 of the 229 units at
each target and level, 91 at `-O2` in VLE. What stopped the rest, GCC
4.9 being older than what the library used with GCC:

- `core/primitives/checked.h` called `__builtin_add_overflow`,
  `__builtin_sub_overflow` and `__builtin_mul_overflow` wherever
  `__GNUC__` was defined, and GCC added them in 5 (132 units).
- `semantics/diag.h` silenced `-Wformat-truncation` with a pragma
  wherever `__GNUC__` was defined and `__clang__` was not, and GCC added
  that warning in 7: GCC 4.9 warns of the option it does not know
  (`-Wpragmas`), and `-Werror` makes that an error. And GCC 4.9's
  `-Wmissing-braces` and `-Wmissing-field-initializers` warn of its
  `Diag d = {0};`, a `Diag`'s first member an array, as of the `{0}` in
  `test/semantics/borrow_test.c`.
- Its `-Waddress` warns where a test passes the address of an object or
  a function's name to a macro that compares it with NULL: `ALGO_FOLD`
  (`test/algo/fold_test.c`), `CANON_DROP` and `CANON_DROP_IF`
  (`test/core/ownership_test.c`) and `ARRAY_FOR`
  (`test/data/array_test.c`); not an array or a string literal, as run
  2 found, so not `diag_test.c`'s calls of `DIAG_PUSH_FMT`.
- NXP's VLE back end fails on `util/random.h`'s `random_bool` at `-O2`,
  in `test/util/random_test.c`: an internal compiler error, "insn does
  not satisfy its constraints" for its `*rotlsi3_internal4`, an AND of
  a rotation with 1.

Since VERIFY-284 `checked.h` takes GCC's overflow builtins from its 5
and `diag.h` its pragma from its 7, the portable C and no pragma before
them, and the check prints every error of a failed compile after its
first 20 lines. Run 2, VERIFY-284's, measured 222 of the 229 units at
each target and level, and 221 at `-O2` in VLE: the seven above, and
`random_test.c`.

Since VERIFY-285 `diag.h`'s `diag_init` writes
`{ .frames = { [0] = { .file = NULL } } }` and `borrow_test.c`
`{ .source = NULL }`: GCC 4.9 warns of missing braces only where it
opens one itself, and of a missing field not where the initializer names
a member (its `c-typeck.c`); Frama-C 25 reads `diag_init` as it read
`{0}`, and MISRA C's rule 9.3 lets designated initializers set part of
an array. And the three tests pass pointer variables. GCC before 7 warns
of an address compared with NULL in a macro's expansion as anywhere; GCC
7 stopped (`from_macro_expansion_at`, its `c-typeck.c`). So a caller
with GCC 4.9 and `-Werror` passes `ALGO_FOLD`, `ALGO_FOLD_RESULT`, their
`_VEC` forms, `ARRAY_FOR`, `CANON_DROP` and `CANON_DROP_IF` a pointer
variable, or adds `-Wno-address` (`docs/architectures.md`). Run 3,
VERIFY-285's, measured the 229 units at each target and level, and 228
at `-O2` in VLE: `random_test.c` fails there, at each run since run 1.

**The compiler's failure.** At `-O2` in VLE, the e200z0, the e200z4
and the e200z4 with its floating-point unit, NXP's VLE back end gives
`random_bool`'s rotate and mask (`util/random.h:237`) the insn
`*rotlsi3_internal4`, whose constraints it then does not satisfy: "insn
does not satisfy its constraints", then "internal compiler error: in
extract_constrain_insn_cached, at recog.c:2117". The code is C99, and
Book E's encoding at `-O2`, VLE at `-O0` and `-Os`, and the `embedded`
job's GCC 13, for Arm and RISC-V, compile it: the fault is NXP's
compiler's.
`compile.pinned` pins those three compiles to fail so; one that compiles,
or fails otherwise, fails the check.

**Enforced since VERIFY-287.** The probe's output must be
`probe.pinned`'s, each compile must pass but the three pinned, which
must fail as pinned, and a failed build of the toolchain fails the job,
as the e5500's does.

**Here.** On Ubuntu 24.04, with GMP's, MPFR's and MPC's headers
(`libgmp-dev`, `libmpfr-dev`, `libmpc-dev`), `flex`, `bison` and `gawk`
installed, and `curl` and `git` to fetch the sources:

```sh
mkdir build-toolchain && cd build-toolchain
sh ../tools/e200/build.sh "$HOME/gcc-toolchain/powerpc-eabivle"
cd ..
export PATH="$HOME/gcc-toolchain/powerpc-eabivle/bin:$PATH"
export CANON_COMPILE_TARGETS="powerpc-eabivle-gcc -mcpu=e200z4 -mhard-float"
tools/e200/probe.sh
tools/embedded_compile_check.sh
```
