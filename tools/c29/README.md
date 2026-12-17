# TI's C29x, with TI's compiler

The `c29` job in `2 · Platforms` compiles every public header, as is and
with `CANON_NO_GNU_EXTENSIONS`, and every test, for TI's C29x CPU, the
core of its C29 real-time microcontrollers, with TI's own compiler,
`c29clang`, from TI's C29 Code Generation Tools 2.2.2.LTS. Nothing is
linked or run: no emulator runs C29 code (VERIFY-291).

**The compiler.** TI publishes the tools, its long-term-support release
2.2.2.LTS of 2026-09-04, at `dr-download.ti.com`, as an installer for
x86-64 Linux, `ti_cgt_c29_2.2.2.LTS_linux-x64_installer.bin` (98694 K),
with its SHA-256 on its download page (`ti.com/tool/download/C29-CGT`):
`7b7e0c32…4181`. The job fetches the installer, checks it against that
SHA-256, keeps it in the Actions cache by it, and runs it unattended;
nothing of it runs here, by the author's rule. `c29clang` is built on
Clang and LLVM and takes the GCC options the check gives it as they are:
no wrapper. TI's guide for it gives it one CPU, `-mcpu=c29.c0`, always
little-endian, and three FPU settings, `-mfpu=f32`, its default, `f64`
and `none`; it predefines `__GNUC__` 4 and `__clang__`, so the headers
take their GNU branches, as with Clang elsewhere. Its types, as
VERIFY-291's run 1 measured them: plain `char` signed; `short` of 16
bits; `int` and `long` of 32; `long long` of 64; `float` of 32; `double`
and `long double` of 64; pointers and `wchar_t` of 32; enumerations of 4
bytes; and `__int128`. TI's guide has plain `char` unsigned and
enumerations packed, and its table of macros `short` of 4 bytes: the
compiler has them otherwise. The FPU setting is in `__C29_OPTF32__` and
`__C29_OPTF64__`; `__C29_OPT64__` is defined at each. The C29 has no
lock-free atomic: `c29clang` gives "the max lock-free size" as 0 bytes.

**The targets**: `-mcpu=c29.c0` at each FPU setting, `-mfpu=f32`,
`-mfpu=f64` and `-mfpu=none`.

**The checks.** `probe.sh` reports what the compiler is: its version,
and at each target the type sizes and types and the byte order, from
the macros `c29clang` predefines (`-dM -E`, at `-std=c99`), whether
plain `char` is signed, an enumeration's size, found by compiling, the
macros that name the compiler, the C standard and the C29, whether a
unit compiles at the check's three levels and under the project's
warning flags, and the instructions `c29clang` gives `x + 1` at `-O2`.
With `PINS`, its output must be that file's, line for line.
`tools/embedded_compile_check.sh` then compiles each unit at the three
levels for each target.

**Runs.** VERIFY-291's run 1 measured, reported only: every header unit
compiled at each target and level, and every test but one,
`lifetime_test.c`. It defines `CANON_LIFETIME_DEBUG`, and at C99 with
`__GNUC__`, `core/primitives/lifetime.h` takes level 2 of its ladder,
GCC's and Clang's `__atomic_fetch_add` on its 8-byte counter of ids;
`c29clang` warns that the access exceeds "the max lock-free size (0
bytes)" (`-Watomic-alignment`), an error under `-Werror`. The library is
as it was, by the author's choice: the builtin falls back to the
runtime's atomic library, as GCC's does where an atomic is not
lock-free, and whether TI's runtime has `__atomic_fetch_add_8`, a
compile-only job does not see. A C29 build of the debug ids under
`-Werror` needs `-Wno-atomic-alignment`, or `CANON_LIFETIME_NO_ATOMICS`
(level 4, not race-free). Since VERIFY-292 the job holds: the probe's
output must be `probe.pinned`'s, run 1's, line for line; the nine
compiles of `lifetime_test.c` must fail at that warning, as
`compile.pinned` pins them; and any other unit that does not compile
fails the job, as a failed install does.
