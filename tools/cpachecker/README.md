# CPAchecker: tools/cbmc/'s harnesses under a second model checker

CBMC (`tools/cbmc/`) checks the functions of `core/` by bounded model
checking: it unrolls each loop to a bound and decides each claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses, and shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. `19 · CPAchecker`
runs it on the harnesses CBMC checks, unchanged (VERIFY-229 to VERIFY-235).

| unit | header | path | job |
|------|--------|------|-----|
| `tools/cbmc/bits.c` | `core/primitives/bits.h`, eighteen functions | `fallback`: `-DCANON_BITS_FORCE_FALLBACK`, the portable code WP proves; `builtins`: GCC's `__builtin_popcountll`, `_clzll`, `_ctzll` and `_bswap16` to `_bswap64` | `cpachecker-bits`: `fallback` held; `builtins` measured (VERIFY-235) |
| `tools/cbmc/checked.c` | `core/primitives/checked.h`, thirty functions | `fallback`: `-DCANON_CHECKED_FORCE_FALLBACK`, the portable code WP proves; `builtins`: GCC's `__builtin_add_overflow`, `_sub_overflow` and `_mul_overflow` | `cpachecker-checked`: `fallback` held (VERIFY-232), but three undecided; `builtins` measured (VERIFY-235) |
| `tools/cbmc/compare.c` | `core/primitives/compare.h`, twenty-four functions | `portable`: its one path, no builtin | `cpachecker-compare`, held (VERIFY-234) |

**The shim.** `cpachecker.py` preprocesses a unit with `shim.h` first
(`gcc -E -P -std=c99 -include shim.h`), which writes CBMC's idioms in
SV-COMP's: a failed `__CPROVER_assert` calls `__assert_fail`, as
`<assert.h>`'s `assert` does, and CPAchecker's default specification,
"Assertion", is that no such call is reachable; a failed
`__CPROVER_assume` calls `abort()`, as SV-COMP's `assume_abort_if_not`
does, and the path ends there; `nondet_u8`, `nondet_u16`, `nondet_u32`
and `nondet_u64` are `__VERIFIER_nondet_uchar`, `_ushort`, `_uint` and
`_ulong`, and `nondet_usize` and `nondet_isize` `_ulong` and `_long`, at
x86_64's LP64, which CPAchecker is given (`--64`); `nondet_i8` to
`nondet_i64` are `__VERIFIER_nondet_char`, `_short`, `_int` and `_long`,
and `nondet_f32` and `nondet_f64` `_float` and `_double`; CBMC's own tests
of NaN, `__CPROVER_isnanf` and `__CPROVER_isnand`, are glibc's `__isnanf`
and `__isnan`, the tool's test of NaN, not `x != x`, the one `compare.h`'s
comparators make (VERIFY-233). Those are the idioms `bits.c`, `checked.c`
and `compare.c` use; a unit that uses others gets theirs when it is
taken. CBMC, given the shimmed source, finds what it finds in `bits.c`
(VERIFY-229), in `checked.c`'s fallback (VERIFY-231) and in `compare.c`
(VERIFY-233), property for property.

**The tool.** CPAchecker 4.3, announced on 2026-11-19, is not in
Ubuntu's archive. The job takes its archive, `CPAchecker-4.3-unix.zip`,
from its Zenodo record, 24339049, "CPAchecker Release 4.3 (unix)", whose
files cannot change once published: 161,729,516 bytes, its MD5 the
record's, as VERIFY-229's run 1 measured, and its SHA-256 pinned in
`cpachecker.yml` (VERIFY-230). The Actions cache keeps it by that SHA-256,
and `sha256sum -c` checks it before it is unpacked, from Zenodo or from
the cache (the author's choices, 2026-12-11). It runs on the runner's
Java, Temurin 25, or 21 where the runner has no 25.

**A run.** Each harness, and the unit's control, is CPAchecker's entry
function in turn (`--entry-function`), with its default configuration and
specification, `--64`, a heap of 6000 MB, and SV-COMP's 900 s of CPU
time, for all the analyses CPAchecker runs side by side (VERIFY-230, the
author's choice), but a harness `LIMITS` gives more: `harness_bits_popcount`,
1800 s, having used 734.8 to 826.6 s of 900 in three runs (VERIFY-234,
the author's choice). Its verdict is CPAchecker's "Verification result":
TRUE, no failed claim reachable; FALSE, one is; UNKNOWN, undecided; or
none, CPAchecker having stopped without one. Each run's CPU time,
CPAchecker's and its children's, is reported beside its wall time
(VERIFY-231). Each harness must be TRUE and the control FALSE, or the run
fails. A notice for each path, "cpachecker bits.h fallback: N of N held
harnesses TRUE; measured, not held: ...; the control FALSE; the slowest
NAME, N s, N s of CPU; M minutes", and one naming CPAchecker's version
and Java's.

**Measured, not held.** `cpachecker.py`'s `MEASURED` names a harness, and
a unit's entry the record that measures the whole unit, whose verdicts
are reported and hold nothing until a record pins them; the notice of a
unit measured counts its verdicts, "measured, not held (VERIFY-NNN): N
harnesses, N TRUE, N UNKNOWN, N FALSE, N without a verdict; ...". Run 1
left `harness_bits_popcount` UNKNOWN within 300 s of CPU, its analyses
sharing them across about four cores; measured again at 900 s, it was
TRUE, in 328.4 s (VERIFY-230), and is held since VERIFY-231. `checked.c`,
measured (VERIFY-231), is held since VERIFY-232. `compare.c`, measured
(VERIFY-233), is held since VERIFY-234. `bits.c`'s and `checked.c`'s
`builtins` paths are measured (VERIFY-235): a unit's entry may name the
record that measures a path of it.

**Undecided, not run.** `cpachecker.py`'s `UNDECIDED` names a harness
CPAchecker left UNKNOWN at its 900 s, with the record that measured it;
it is not run, and the path's notice names it, as `cbmc.py`'s undecided
runs are (VERIFY-232, the author's choice): `checked.c`'s
`harness_checked_mul`, `harness_checked_mul_u64` and
`harness_checked_mul_isize`, the 64-bit multiplications checked against a
128-bit product, the three CBMC leaves undecided too (VERIFY-215,
VERIFY-231). `cpachecker.py check`, in `8 · Records`, holds each entry of
`MEASURED` and `UNDECIDED` to a path and a harness of its unit, and each
record to naming what it measures.

    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/checked.c --tool DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/compare.c --tool DIR
    python3 tools/cpachecker/cpachecker.py check

`run` writes each unit's preprocessed source and each harness's output to
`cpachecker_out/`, run from the repository's root; `--report-only` makes
it hold nothing, as run 1 did. Nothing of CPAchecker is run outside CI.

**Trusted**: CPAchecker 4.3 and its SMT solvers, the Java runtime, the
preprocessor (`gcc -E`), and the archive, held to its pinned SHA-256.
