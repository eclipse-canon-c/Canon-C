# TI's C6000 DSPs, with TI's compiler

The `c6000` job in `2 · Platforms` compiles every public header, as is
and with `CANON_NO_GNU_EXTENSIONS`, and every test, for TI's C6000 DSPs
with TI's own compiler, `cl6x`, from TI's C6000 Code Generation Tools
8.5.0.LTS. Nothing is linked or run: no emulator runs C6000 code
(VERIFY-288).

**The compiler.** TI publishes the tools, its long-term-support release
8.5.0.LTS of 2025-07-15, at
`dr-download.ti.com`, as an installer for x86-64 Linux,
`ti_cgt_c6000_8.5.0.LTS_linux-x64_installer.bin` (42904 K), with its
SHA-256 on its download page
(`ti.com/tool/download/C6000-CGT`): `772511aa…b37c`. The job fetches the
installer, checks it against that SHA-256, keeps it in the Actions cache
by it, and runs it unattended; nothing of it runs here, by the author's
rule. `cl6x` is not GCC: its own front end, and its own options. TI
documents it in its compiler's guide (SPRUI04): plain `char` signed, `int`
and `long` of 32 bits, `long long` and `double` of 64, `long double` the
same as `double`, `size_t` an `unsigned int`; little-endian unless `-me`;
it predefines `_TMS320C6X`, the core's `_TMS320C6400_PLUS`,
`_TMS320C6740` or `_TMS320C6600`, `__TI_EABI__` and, with the GNU
extensions on (its default), `__TI_GNU_ATTRIBUTE_SUPPORT__`; TI's guide
names no `__GNUC__`, so the headers take their portable branches, as
with MSVC or tcc.

**The targets**: the C66x (`-mv6600`), the C674x (`-mv6740`) and the
C64x+ (`-mv6400+`, cl6x's default), each little-endian, and the C66x
big-endian (`-mv6600 -me`).

**The checks.** `probe.sh` reports what the compiler is: its version, and
at each target the macros it predefines (`--preproc_macros`, at
`--c99`), the type sizes, found by compiling, whether plain `char` is
signed, whether an empty unit compiles at the check's three levels and
under the project's warning flags, and the instructions `cl6x` gives
`x + 1`. With `PINS`, its output must be that file's, line for line.
`tools/embedded_compile_check.sh` then compiles each unit at the three
levels for each target, through `cl6x-gcc`, which takes the check's GCC
options to `cl6x`'s: `-std=c99` is `--c99`; `-Werror` is
`--emit_warnings_as_errors`; `-Wall`, `-Wextra` and `-Wpedantic` have no
counterpart and are dropped, `cl6x`'s warnings being on by default; `-O0`
is `--opt_level=off`, `-Os` `--opt_level=2 --opt_for_speed=0`, `-O2`
`--opt_level=2`; `-I`, `-D`, `-c` and `-o` are `--include_path`,
`--define`, `--compile_only` and `--output_file`. Its own headers come
after the project's directories, as GCC's do, and its diagnostics carry
their numbers.

**Runs.** VERIFY-288's run 1 measured, reported only: every header unit
compiled at each target and level, and every test but four, each failing
at a warning of `cl6x`'s own, an error under `--emit_warnings_as_errors`:
`fold_test.c`'s unsigned index compared with a constant length of 0
(#188-D), `array_test.c`'s constant controlling expression (#238-D),
`borrow_test.c`'s functions never referenced (#179-D) and `diag_test.c`'s
unreachable statement (#112-D). VERIFY-289 fixed the four, in the tests'
code, and the probe's reading of the macros and of the listing; its run 2
compiled every unit at each target and level, reported only. Since
VERIFY-290 the job holds: the probe's output must be `probe.pinned`'s,
run 2's, line for line, but the blank line `cl6x -version` prints, which
the probe leaves out; and a header or test that does not compile with
`cl6x` at a target and level fails the job, as a failed install does.
