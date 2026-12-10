# CPAchecker: tools/cbmc/'s harnesses under a second model checker

CBMC (`tools/cbmc/`) checks the functions of `core/` by bounded model
checking: it unrolls each loop to a bound and decides each claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses, and shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. `19 · CPAchecker`
runs it on the harnesses CBMC checks, unchanged (VERIFY-229).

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
Ubuntu's archive. `fetch` reads its Zenodo record, 24339049, "CPAchecker
Release 4.3 (unix)", whose files cannot change once published, downloads
the one archive it lists, checks it against the MD5 the record gives,
prints its size, MD5 and SHA-256, and unpacks it (the author's choice,
2026-12-11). It runs on the runner's Java, Temurin 25, or 21 where the
runner has no 25.

**A run.** Each harness, and the unit's control, is CPAchecker's entry
function in turn (`--entry-function`), with its default configuration and
specification, `--64`, at most 300 s of CPU time and a heap of 6000 MB.
Its verdict is CPAchecker's "Verification result": TRUE, no failed claim
reachable; FALSE, one is; UNKNOWN, undecided; or none, CPAchecker having
stopped without one. A notice for each path: "cpachecker bits.h
fallback: 18 harnesses, N TRUE, N UNKNOWN, N FALSE, N without a verdict;
the control VERDICT; the slowest NAME, N s; M minutes", and one naming
CPAchecker's version and Java's.

**Run 1 measures** (VERIFY-229, as the author chose for every tool CI
downloads: CI measures first). With `--report-only` the job reports each
verdict and blocks on none; the next record pins the archive's SHA-256
and the verdicts, and without `--report-only` a harness not TRUE, or a
control not FALSE, fails the run.

    python3 tools/cpachecker/cpachecker.py fetch DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR --report-only

`run` writes each unit's preprocessed source and each harness's output to
`cpachecker_out/`, run from the repository's root. Nothing of CPAchecker
is run outside CI.

**Trusted**: CPAchecker 4.3 and its SMT solvers, the Java runtime, the
preprocessor (`gcc -E`), and Zenodo's copy of the release, held to the
MD5 its record gives.
