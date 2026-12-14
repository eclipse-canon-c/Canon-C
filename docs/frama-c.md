# Frama-C in Canon-C's CI

CI runs Frama-C 29.0 (Copper), released on 2024-06-06, pinned in
`.github/actions/framac-setup` with Why3 1.7.2, Alt-Ergo 2.6.3, Z3 4.15.2,
CVC5 1.2.1 and OCaml 4.14.2. The current release is 33.0 (Arsenic), of
2026-07-24, four releases on; 34.0 (Selenium) has been in beta since
2026-11-13 ([Frama-C's news](https://frama-c.com/html/news.html)).

This document audits Frama-C's place in the CI, in parts, a record each:
the plugins CI runs, on what and where, and the release it pins against
the current one (VERIFY-255); what each plugin leaves out, and why
(VERIFY-256). To follow: the plugins CI does not run, and whether they
would fit; and the dispositions in `docs/deviations.md` that no longer
hold.

## The plugins CI runs

Ten of Frama-C's plugins, beside its kernel, which parses each unit with
its own preprocessing flags (`-cpp-extra-args`) at its machine model
(`-machdep`). Where each check stands is in `docs/verification.md`.

| plugin | what it does here | on what | where |
|--------|-------------------|---------|-------|
| WP | proves each function's contract, with the memory model Typed or Typed+Cast, and Alt-Ergo, Z3 and CVC5 through Why3 | the 27 proof units at x86_64; the ten units of `core/` and `compare.h`'s order at nine more models; twelve units below Tier 1 at MSP430X's small model and sixteen at Cortex-M4 | `4` to `7`, `10`, `11`; `13` proves each unit once with each prover alone (VERIFY-065); `12` adds Coq for `bits.h`'s twelve goals the provers leave (VERIFY-061) |
| WP's smoke tests | a goal of `\false` where WP's hypotheses may contradict each other (`-wp-smoke-tests`), the failures pinned | the 27 proof units | `16` (VERIFY-088) |
| RTE | a goal at each operation that can go wrong, through WP's `-wp-rte` | every unit WP proves | as WP |
| Variadic | translates the calls of variadic functions; turned off for `diag.h`, whose stdio declarations do not bind otherwise (`-variadic-no-translation`) | all Frama-C parses here | every job; off in `diag.h`'s WP jobs and in MetAcsl's |
| Eva | analyses a program that uses each unit, from its `main`: the alarms, and the calls whose preconditions it finds invalid or cannot decide | 27 programs, at the ten models of the proofs | `14` (VERIFY-066) |
| MdR | Eva's alarms as SARIF, for code scanning | as Eva | `14`'s total (VERIFY-082) |
| Report | the statuses of Eva's, Aoraï's and MetAcsl's runs as CSV (`-report-csv`), which the scripts read | as those | `14`, `15` |
| E-ACSL | instruments each program, which is then compiled and run, checking its annotations as it runs | Eva's programs | `14`'s `e-acsl` job (VERIFY-083) |
| Aoraï | three of the library's call-order rules as automata, which Eva checks on the programs Aoraï instruments | the programs that use those rules, and programs written to keep or break each | `14`'s `aorai` job (VERIFY-085) |
| MetAcsl | two of the library's cross-cutting rules, the contract handler's writes and the heap's calls, as four meta-properties, written as checks that WP proves | the 27 proof units, and two programs that break the rules on purpose | `15`, MetAcsl 0.7 installed by each job (VERIFY-086, VERIFY-250) |
| Metrics | each function's cyclomatic complexity and its statements, pinned | each public header's functions, as shipped for release (`NDEBUG`), at x86_64: 859 functions | `2`'s `metrics` job (VERIFY-081, VERIFY-248) |

CI runs none of Frama-C's other plugins: not From nor NonTerm, nor
Inout, Callgraph, Slicing, Impact, Sparecode, Instantiate, Alias, Studia,
Volatile or Frama-Clang. Which of them would check something these do not
is the audit's third part.

## What each plugin leaves out, and why

What each check does not claim, with where it is argued. A plugin that
reports checks nothing of its own: MdR and Report carry Eva's, Aoraï's and
MetAcsl's results to the scripts and to code scanning.

**WP, with RTE** (`docs/verification.md`, "The proved configuration"):

- **The checks the code makes.** Every proof job preprocesses with
  `-DCANON_NO_REQUIRE -DNDEBUG`: `require` and `ensure` are nothing, and
  the proofs assume the contracts' preconditions. A contract handler of
  the caller's own that returns runs the function outside the proof.
- **The code a compiler builds,** where `__FRAMAC__` selects other code:
  `checked.h`'s and `bits.h`'s portable fallbacks, not GCC's builtins;
  `sizes.h`'s alignment of 16, Frama-C 29 having no `_Alignof`;
  `mem_secure_zero`'s volatile loop, not `memset_s`; the default contract
  handler's body, a loop, not `fprintf` and `abort`; `lifetime.h`'s plain
  counter, not its three atomic levels, and no container's lifetime
  plumbing. CBMC checks the builtins and lifetime's levels 1, 2 and 4
  ("CBMC and CPAchecker, side by side").
- **Other types, other options, other models.** Generic code is proved at
  the types its drivers instantiate, and a comparator, hash or equality
  function of the caller's own is outside the proof; `CANON_STRICT`,
  `CANON_ARENA_DEBUG`, `CANON_NO_REGION_PARENT`,
  `CANON_RESULT_ANON_UNION` and `CANON_NO_GNU_EXTENSIONS` are set by no
  proof job, and overridable bounds are proved at their defaults; every
  unit is proved at x86_64 and at Cortex-M4, `core/`'s ten at eight more
  models, and twelve units at MSP430X's small model: at no other.
- **678 goals unproved,** each named in `docs/deviations.md` with its
  argument, the goal at a call through a function pointer among them,
  `\valid_function`, which WP 29 does not implement.
- **What RTE does not check**: a pointer computed or read outside its
  object or after it ends (no proof job sets `-warn-invalid-pointer`;
  VERIFY-057's probe does); the relational comparison of pointers into
  different objects; reads of uninitialised objects; unsequenced side
  effects; concurrency (its section on what "no run-time error" covers).
- **What is trusted**: the kernel, RTE, Variadic and WP's goals and memory
  models; Why3 and the three provers, and Coq's kernel for `bits.h`'s
  twelve; the preprocessor; Frama-C's specifications of the C library;
  three declarations the project adds for its stdio calls.

**WP's smoke tests** (`docs/verification.md`, "WP's smoke tests, on each
push"): a smoke test that passes is a test, not a proof that its point is
reachable: a contradiction no prover finds in its 2 s is not seen. A
failure that appears where another of the same name disappears leaves the
count as it was. They run on the pushes that can affect a unit, not on
pull requests.

**Variadic**: in `diag.h`'s jobs its translation is off, and the calls of
`snprintf` and `fprintf` rest on the trusted declarations (VERIFY-017);
Eva reads Frama-C's own specifications of them instead.

**Eva** (`tools/eva/README.md`): what holds of its programs, at its
models, under its assumptions, its machine model and Frama-C's
specifications of the C library, not of every program that uses Canon-C.
It over-approximates: each alarm, assertion and precondition it leaves
open is pinned, read, and fixed or argued there. It takes
`ptr_align_padding`'s contract for its code (`-eva-use-spec`), which WP
proves.

**E-ACSL** (`tools/eva/README.md`, "E-ACSL"): the values a program takes,
not all it could, at x86_64. Of the 27 programs, 11 run to their end, 6
stop in its translation (`mkBinOp`) and 10 do not finish, its stack
overflowing or 300 s passing (VERIFY-083, VERIFY-084). It never checks an
`assigns` clause.

**Aoraï** (`docs/verification.md`, "Call-order rules (Aorai)"): an
automaton knows calls, not objects, so it reads a program's maps, buffers
and views each as one; the rules hold of the programs checked, not of
every program; `region.h` has no rule, Aoraï stopping at a call through a
function pointer without a `calls` clause; WP takes no part.

**MetAcsl** (`docs/verification.md`, "Cross-cutting rules (MetAcsl)"): a
call through a pointer the caller passed, whose callee its check of writes
takes to write nothing, in 102 of the pinned functions; `vec_int_fill` in
the vec unit, whose loop loses its annotations without `-CC`; the
functions outside the 27 units, `util/str/`'s and `data/convenience/`'s,
which allocate, among them, and the units at other types and in other
configurations than the proofs'; diag's stdio calls. A check "Partially
proven" rests on its unit's loop invariants and its callees' contracts,
which the unit's proof job proves.

**Metrics** (`tools/metrics/metrics.py`): syntactic counts, nothing
proved, of the release build (`NDEBUG`) at x86_64; complexity and
statements pinned, the other counts printed.

## The release

| release | codename | out |
|---------|----------|-----|
| 29.0 | Copper | 2024-06-06; CI pins it |
| 30.0 | Zinc | 2024-12-05 |
| 31.0 | Gallium | 2025-06-24 |
| 32.0, 32.1 | Germanium | 2025-12-03, 2026-03-16 |
| 33.0 | Arsenic | 2026-07-24; the current release |
| 34.0~beta | Selenium | 2026-11-13 |

Of the changes since 29.0 in Frama-C's changelog, these touch what CI
runs ([changelog](https://frama-c.com/html/changelog.html)):

| release | change | what it touches here |
|---------|--------|----------------------|
| 30.0 | RTE: "Fixed missing assertion on modulo signed overflow" | a new goal at a signed `%`, in the units that have one |
| 30.0 | WP: `-wp-par` defaults to the number of logical cores | one job of `6` sets it |
| 31.0 | Kernel: "Undefine some predefined GCC macros, to minimize parsing errors due to unsupported compiler extensions" | the headers' tests of GCC's macros, as Frama-C preprocesses them |
| 31.0 | Eva: a missing `assigns` or `\from` clause is an error by default | Eva's programs, where a function called has no such clause |
| 32.0 | Kernel: `-std`, C11 by default; `_Alignas` and `_Alignof` | `-c11`, which `metrics.py` passes; `sizes.h`'s alignment under `__FRAMAC__`, 16 because 29 has no `_Alignof` |
| 32.0 | Variadic moved into the kernel; `-variadic-no-translation` becomes `-no-variadic-translation` | `diag.h`'s jobs in `5` and `10`, `agreement.py` (`13`), `metacsl.py` (`15`) and a probe |
| 32.0 | RTE: "Add generation of pointer alignment annotation" | goals at pointer accesses, where `-wp-rte` adds them |
| 32.0 | Eva: pointer alignment verification | Eva's alarms |
| 33.0 | WP: `-wp-subst`, `-wp-qed` and `-wp-list-provers` for `-wp-simpl`, `-wp-let` and `-wp-detect`; `-wp-cache-env` removed; "Warnings for unsupported RTEs" | none of the old options is passed here |
| 33.0 | E-ACSL: `-e-acsl-full-mmodel` renamed `-e-acsl-full-mtracking` | not passed here |

The setup changes too: opam's frama-c 33.0 needs Why3 1.8.2 or a later
1.8 ([opam](https://ocaml.org/p/frama-c/latest)), where CI pins 1.7.2, and
still takes OCaml 4.14. MetAcsl's latest release, 0.11, came on
2026-09-08, after 33.0 ([Frama-C's feed](https://frama-c.com/feed/everything.xml));
CI installs 0.7, for 29.0.

An upgrade measures again all that these give: each unit's WP pins, at
x86_64 and at each model, the prover agreement, the smoke tests' pins,
Eva's pins at the ten models and its SARIF, E-ACSL's, Aoraï's and
MetAcsl's pins, the Metrics pins, and Coq's twelve scripts, which Why3
prints for Coq. The goals WP generates move with RTE, Qed and Why3, and
each pin with them.
