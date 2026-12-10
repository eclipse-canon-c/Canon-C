# CPAchecker: tools/cbmc/'s harnesses under a second model checker

CBMC (`tools/cbmc/`) checks the functions of `core/` by bounded model
checking: it unrolls each loop to a bound and decides each claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses, and shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. `19 · CPAchecker`
runs it on the harnesses CBMC checks, unchanged (VERIFY-229, VERIFY-230).

| unit | header | path |
|------|--------|------|
| `tools/cbmc/bits.c` | `core/primitives/bits.h`, eighteen functions | `fallback`: `-DCANON_BITS_FORCE_FALLBACK`, the portable code WP proves |

**The shim.** `cpachecker.py` preprocesses a unit with `shim.h` first
(`gcc -E -P -std=c99 -include shim.h`), which writes CBMC's idioms in
SV-COMP's: a failed `__CPROVER_assert` calls `__assert_fail`, as
`<assert.h>`'s `assert` does, and CPAchecker's default specification,
"Assertion", is that no such call is reachable; a failed
`__CPROVER_assume` calls `abort()`, as SV-COMP's `assume_abort_if_not`
does, and the path ends there; `nondet_u16`, `nondet_u32` and
`nondet_u64` are `__VERIFIER_nondet_ushort`, `_uint` and `_ulong`, at
x86_64's LP64, which CPAchecker is given (`--64`). Those are the idioms
`bits.c` uses; a unit that uses others gets theirs when it is taken.
CBMC, given the shimmed source, finds what it finds in `bits.c`
(VERIFY-229).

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
author's choice). Its verdict is CPAchecker's "Verification result":
TRUE, no failed claim reachable; FALSE, one is; UNKNOWN, undecided; or
none, CPAchecker having stopped without one. Each harness must be TRUE
and the control FALSE, or the run fails. A notice for each path:
"cpachecker bits.h fallback: N of N held harnesses TRUE; measured, not
held: ...; the control FALSE; the slowest NAME, N s; M minutes", and one
naming CPAchecker's version and Java's.

**Measured, not held.** `cpachecker.py`'s `MEASURED` names a harness
whose verdict is reported and holds nothing until a record pins it:
`harness_bits_popcount`, UNKNOWN within 300 s of CPU in run 1, where its
analyses shared 300 s across about four cores; CBMC proves its claim, the
SWAR algorithm's 64-bit multiply against a loop of 64 iterations, in
about two minutes. VERIFY-230 measures it at 900 s, and the record after
pins it. `cpachecker.py check`, in `8 · Records`, holds each entry to a
path and a harness of its unit, and its record to naming the harness.

    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR
    python3 tools/cpachecker/cpachecker.py check

`run` writes each unit's preprocessed source and each harness's output to
`cpachecker_out/`, run from the repository's root; `--report-only` makes
it hold nothing, as run 1 did. Nothing of CPAchecker is run outside CI.

**Trusted**: CPAchecker 4.3 and its SMT solvers, the Java runtime, the
preprocessor (`gcc -E`), and the archive, held to its pinned SHA-256.
