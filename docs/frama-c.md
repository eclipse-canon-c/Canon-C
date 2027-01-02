# Frama-C in Canon-C's CI

CI runs Frama-C 29.0 (Copper), released on 2024-06-06, pinned in
`.github/actions/framac-setup` with Why3 1.7.2, Alt-Ergo 2.6.3, Z3 4.15.2,
CVC5 1.2.1 and OCaml 4.14.2. The current release is 33.0 (Arsenic), of
2026-07-24, four releases on; 34.0 (Selenium) has been in beta since
2026-11-13 ([Frama-C's news](https://frama-c.com/html/news.html)).

This document audits Frama-C's place in the CI, in four parts, a record
each: the plugins CI runs, on what and where, and the release it pins
against the current one (VERIFY-255); what each plugin leaves out, and
why (VERIFY-256); the plugins CI does not run, and whether they would
check what those leave out (VERIFY-257); and the dispositions in the
records and the documents that no longer held, corrected (VERIFY-258).

## The plugins CI runs

Ten of Frama-C's plugins, beside its kernel, which parses each unit with
its own preprocessing flags (`-cpp-extra-args`) at its machine model
(`-machdep`). Where each check stands is in `docs/verification.md`.

| plugin | what it does here | on what | where |
|--------|-------------------|---------|-------|
| WP | proves each function's contract, with the memory model Typed or Typed+Cast, and Alt-Ergo, Z3 and CVC5 through Why3 | the 28 proof units at x86_64 and at Cortex-M4, and there the families of `7`: contracts in macros' bodies, `algo/`'s nine modules and nine headers of `util/`; the ten units of `core/`, `saturating.h` and `compare.h`'s order at ten more models (eight until VERIFY-368); thirteen units below Tier 1 at MSP430X's small model | `4` to `7`, `10`, `11`; `13` proves each unit once with each prover alone (VERIFY-065); `12` adds Coq for `bits.h`'s twelve goals the provers leave (VERIFY-061) |
| WP's smoke tests | a goal of `\false` where WP's hypotheses may contradict each other (`-wp-smoke-tests`), the failures pinned | the 28 proof units | `16` (VERIFY-088) |
| RTE | a goal at each operation that can go wrong, through WP's `-wp-rte` | every unit WP proves | as WP |
| Variadic | translates the calls of variadic functions; turned off for `diag.h`, whose stdio declarations do not bind otherwise (`-variadic-no-translation`) | all Frama-C parses here | every job; off in `diag.h`'s WP jobs and in MetAcsl's |
| Eva | analyses a program that uses each unit, from its `main`: the alarms, and the calls whose preconditions it finds invalid or cannot decide | 30 programs, at the ten models of the proofs | `14` (VERIFY-066) |
| MdR | Eva's alarms as SARIF; code scanning gets those that no pin holds | as Eva | `14`'s total (VERIFY-082, VERIFY-418) |
| Report | the statuses of Eva's, Aoraï's and MetAcsl's runs as CSV (`-report-csv`), which the scripts read | as those | `14`, `15` |
| E-ACSL | instruments each program, which is then compiled and run, checking its annotations as it runs | Eva's programs | `14`'s `e-acsl` job (VERIFY-083) |
| Aoraï | three of the library's call-order rules as automata, which Eva checks on the programs Aoraï instruments | the programs that use those rules, and programs written to keep or break each | `14`'s `aorai` job (VERIFY-085) |
| MetAcsl | two of the library's cross-cutting rules, the contract handler's writes and the heap's calls, as four meta-properties, written as checks that WP proves | the 28 proof units, and two programs that break the rules on purpose | `15`, MetAcsl 0.7 installed by each job (VERIFY-086, VERIFY-250) |
| Metrics | each function's cyclomatic complexity and its statements, pinned | each public header's functions, as shipped for release (`NDEBUG`), at x86_64: 939 functions | `2`'s `metrics` job (VERIFY-081, VERIFY-248) |

CI runs none of Frama-C's other plugins. Which of them would check what
these leave out is "The plugins CI does not run", below.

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
  the default contract
  handler's body, a loop, not `fprintf` and `abort`; `lifetime.h`'s plain
  counter, not its three atomic levels, and no container's lifetime
  plumbing. CBMC checks the builtins and lifetime's levels 1, 2 and 4
  ("CBMC and CPAchecker, side by side").
- **Other types, other options, other models.** Generic code is proved at
  the types its drivers instantiate. A comparator, a predicate, a mapping or a
  hash function of the caller's own is inside the proof where it writes nothing
  and answers by what it is given (VERIFY-370, VERIFY-414, VERIFY-427), and
  outside it otherwise, as an equality of a map's keys other than `==` is.
  `CANON_STRICT`,
  `CANON_ARENA_DEBUG`, `CANON_NO_REGION_PARENT`,
  `CANON_RESULT_ANON_UNION` and `CANON_NO_GNU_EXTENSIONS` are set by no
  proof job, and overridable bounds are proved at their defaults; every
  unit and each of `7`'s families is proved at x86_64 and at Cortex-M4,
  `core/`'s ten and `saturating.h`'s at ten more models, and thirteen units
  at MSP430X's small model: at no other.
- **639 goals unproved** in the 28 units, and in `7`'s families those that
  `vmacros/vdrivers/cc_pins/` names, each argued in `docs/deviations.md`, the
  goal at a call through a function pointer among them, `\valid_function`,
  which WP 29 does not implement.
- **What RTE does not check**: a pointer computed or read outside its
  object or after it ends (no proof job sets `-warn-invalid-pointer`;
  VERIFY-057's probe does); the relational comparison of pointers into
  different objects; reads of uninitialised objects; unsequenced side
  effects; concurrency (its section on what "no run-time error" covers).
- **What is trusted**: the kernel, RTE, Variadic and WP's goals and memory
  models; Why3 and the three provers, and Coq's kernel for 52 goals that they
  leave; the preprocessor; Frama-C's specifications of the C library;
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
not all it could, at x86_64. Of the 30 programs, 16 run to their end with every contract, and 8 without those of 17 functions,
which it cannot translate, or translates wrongly; the other six are measured again
(VERIFY-456, `tools/eva/functions.py`). It never checks an `assigns` clause.

**Aoraï** (`docs/verification.md`, "Call-order rules (Aorai)"): an
automaton knows calls, not objects, so it reads a program's maps, buffers
and views each as one; the rules hold of the programs checked, not of
every program; `region.h` has no rule, Aoraï stopping at a call through a
function pointer without a `calls` clause; WP takes no part.

**MetAcsl** (`docs/verification.md`, "Cross-cutting rules (MetAcsl)"): a
call through a pointer the caller passed, whose callee its check of writes
takes to write nothing, in 102 of the pinned functions; `vec_int_fill` in
the vec unit, whose loop loses its annotations without `-CC`; the
functions outside the 28 units, `util/str/`'s and `data/convenience/`'s,
which allocate, among them, and the units at other types and in other
configurations than the proofs'; diag's stdio calls. A check "Partially
proven" rests on its unit's loop invariants and its callees' contracts,
which the unit's proof job proves.

**Metrics** (`tools/metrics/metrics.py`): syntactic counts, nothing
proved, of the release build (`NDEBUG`) at x86_64; complexity and
statements pinned, the other counts printed.

## The plugins CI does not run

Frama-C 29.0's package has 23 plugins besides the nine CI runs
([its libraries](https://ocaml.org/p/frama-c/29.0/doc/index.html)); later
releases add three and remove two. Others are distributed apart from
Frama-C, as MetAcsl is, or are proprietary, archived or a third party's.
Each is set here against the section above, from its own documentation
([Frama-C's list of plugins](https://frama-c.com/html/kernel-plugin.html),
and a plugin's sources where the list has none). Of 29.0's, From would
check what no job here checks, and Instantiate would change what WP
proves past `memcmp`; after an upgrade to 33.0, Typestates would check
per object what Aoraï checks per program. The rest check nothing these
leave out.

**From**, with `-from-verify-assigns`: "verification of assigns/from
clauses for functions with bodies", against the dependencies From
computes from Eva's results
([its options](https://ocaml.org/p/frama-c/29.0/doc/src/frama-c-from.core/from_parameters.ml.html)).
Three contracts here state a `\from`, each of its result: `diag.h`'s
`diag_frame_at`, `diag_root` and `diag_latest`. Nothing checks them. WP
proves an `assigns` clause, not its `\from` ("Proving ACSL assigns-from
clauses is not implemented",
[its manual](https://frama-c.com/download/frama-c-wp-manual.pdf), 33.0's);
E-ACSL checks no `assigns` clause; Eva's job reads its alarms, the
preconditions at calls and the programs' own checks. Each clause names
`d`, and `diag_frame_at`'s `i` too; none names `d->depth`, which each
result depends on. Eva's `diag.c` calls all three: what From finds of
them, a run would say.

**Instantiate** replaces a call of a C library function that takes
`void *` with a call of a specialization at the call's types, whose
contract it writes: "the contract of the generated function is
considered verified"
([its page](https://frama-c.com/fc-plugins/instantiate.html)). It
specializes `memcmp`, `memcpy`, `memmove`, `memset` in part, `malloc`,
`calloc` and `free`. Nine functions here call `memcmp`, whose contract
requires that no byte compared holds a dangling address. WP's model makes
that false at each call, and on the path through it WP proves nothing
(`docs/verification.md`, "Past `memcmp`'s call"); the smoke tests pin
those paths. With Instantiate the nine calls' preconditions would
be its specialization's, and its contract trusted in place of the C
library's: whether WP proves them, and so proves those paths of
something, a run would say.

**Typestates**, distributed apart, for 33.0 on (its first release needs
Frama-C 33, and a beta for 34.0 followed): an automaton for a type, its
edges named by functions, and a state for each object of the type,
updated at each call on it. It writes the automaton into the code as
annotations and ghost code, which WP, Eva or E-ACSL then check
([its page](https://frama-c.com/fc-plugins/typestates.html),
[its package](https://ocaml.org/p/frama-c-typestates)). Aoraï's limits
here are an automaton that knows calls, not objects, and a check WP takes
no part in (above): Typestates would keep a state for each map, buffer
and view, and WP could prove its annotations. Whether the three call-order
rules can be written in it is for a record after an upgrade; for objects
allocated dynamically it needs `-typestates-alloc-eva`, whose code Eva
alone can check.

The other twenty-one of 29.0's:

| plugin | what it does | against the section above |
|--------|--------------|---------------------------|
| NonTerm | from Eva's results, the statements of a program that never terminate or are never reached ([its source](https://ocaml.org/p/frama-c/29.0/doc/src/frama-c-nonterm.core/nonterm_run.ml.html)) | termination is WP's, a goal for each function |
| Alias, Callgraph, Inout, PDG, Scope, Occurrence, Impact, Security slicing, Loop analysis, Reduc; Postdominators and Users, removed in 30.0 and 33.0 | compute: aliases, the calls, inputs and outputs, dependences, uses and definitions, what a change reaches, loop bounds for Eva, annotations from Eva's results | they check nothing |
| Slicing, Sparecode, semantic constant folding, Obfuscator | transform the code | they check nothing |
| Studia, Dive, the server and its API generator | serve Frama-C's graphical interfaces | they check nothing |

**After 29.0**: Region, in 30.0's package, prints each function's memory
regions; 32.0 open-sourced the ACSL importer, which imports annotations
from other files, and Volatile, which binds a volatile location's reads
and writes to functions the user writes, in a project of its own on which
Eva runs ([its page](https://frama-c.com/fc-plugins/volatile.html)). The
proved code's one volatile access is `mem_secure_zero`'s store: WP proves
its contract, which states what it writes, and CBMC checks that each byte
is 0 after it (`harness_mem_secure_zero`).

**Apart from Frama-C**, besides MetAcsl and Typestates: RPP, an early
prototype, proves relational properties, which relate several calls
([its page](https://frama-c.com/fc-plugins/rpp.html)); its example, a
comparator's antisymmetry and transitivity, WP proves here of `compare.h`'s
24 comparators (`frama-c-compare-order`), and a program can prove it so of a
comparator of its own.
Frama-Clang parses C++: Canon-C is C, and what its headers say otherwise to
a C++ compiler (`core/primitives/types.h`, "C++") the tests check, compiled
as C++ (`21 · C++`, VERIFY-335). LTest's tools serve test coverage, which
the section above does not take up.

**Proprietary, archived or a third party's**, the rest of Frama-C's
list. Those for concurrent programs take up something the section above
lists, concurrency, which WP does not model: Mthread is proprietary and
Conc2seq archived; DeadlockF, a third party's, finds deadlocks between
mutexes, and Canon-C takes no lock (`docs/thread-safety.md`).

So none of them reaches the code a compiler builds, the other types,
options and models, the contracts that E-ACSL leaves out, or
the functions MetAcsl pins; and the plugins for concurrency are
proprietary or archived.

## Dispositions that no longer held

A disposition says what the proofs do with a part of the library:
proved, proved elsewhere, documented and tested, not applicable, or
open. A goal's is checked: `record_coverage.py`, in `8 · Records`, joins
each goal the records argue to the pins, and fails on one no pin names.
A header's or a macro family's is prose, which no check read until
VERIFY-381, since when `tools/doc_tables.py` compares the tables' figures
with the pins there; the words beside them it does not read. These are
the ones a later record changed while the prose stayed; each is
corrected here, a record's by a dated note, its text as committed.

**The macro families VERIFY-025 settled.** VERIFY-025 found that GCC's
`-CC` keeps a macro body's contracts through expansion, and since
2026-09-21 `7 · Proofs: -CC` proves six families' contracts so:
`DEFINE_SLICE`, `DEFINE_RESULT_*`, `DEFINE_OPTION_*`,
`DEFINE_BORROWED_SLICE`, `IMPL_VEC_*` and `IMPL_DEQUE_*`; and since VERIFY-369
and VERIFY-374 `DEFINE_VEC_SLICE`'s, `DEFINE_PRIORITY_QUEUE`'s and those of
`algo/`'s macros. It corrected the passages it found; these still said
otherwise:

| where | what it said | what holds |
|-------|--------------|------------|
| `verification.md`, borrow.h's row and section; `vmacros.md`'s list of single-file families; VERIFY-016 | `DEFINE_BORROWED_SLICE` parked, outside the verified surface, its disposition open | its contracts proved under `-CC` at `i32`, every goal but the fourteen borrow.h's own unit leaves |
| `verification.md`, ownership.h's row | N/A, `DEFINE_OWNED` and `DEFINE_BORROWED` following "the DEFINE_SLICE(T) disposition" | eight functions a type, with no contract and no WP unit, open in `vmacros.md`; CBMC checks them (VERIFY-228) |
| `verification.md`, the typed macros of memory.h, arena.h and pool.h; VERIFY-010 | not WP-verified, because the preprocessor strips ACSL from a macro body | not WP-verified, because each is an expression over a function its header proves, with no function of its own to carry a contract |
| VERIFY-025's own header | Enforcement: "Not yet" | enforced since 2026-09-21, as its "CI addendum" says |

Left as they are, since a change to them starts most of CI, and named
here for the next change to each: `core/slice.h`'s first comment, "NOT
WP-verified in this baseline" and "validated by testing and fuzzing
only", which its own "Verification scope" contradicts;
`semantics/borrow.h`'s, "deliberately outside the verified surface";
`core/memory.h`'s and `core/arena.h`'s on their typed macros, which give
the stripping as the reason; and the comments of `5`'s borrow job. (`6`'s
priority queue job, named here too, has new ones since VERIFY-427.)

**Pointers to a list that did not hold them.** `verification.md`'s card
of range.h parks `RANGE_FOR` "per `docs/vmacros.md`", and `6`'s priority
queue job parks `DEFINE_PRIORITY_QUEUE`'s 17 typed wrappers there too;
the list named neither. Both are on it now. Since VERIFY-369 the 17 are
proved, by `7`'s family `pq`, and `RANGE_FOR` is document-only, as the author
chose on 2026-12-25.

**A header without a row.** `core/primitives/memops.h`, since VERIFY-177
the declarations of the five `<string.h>` functions a freestanding build
needs, had none in `verification.md`'s table of `core/primitives/`. Its
own comment gives its disposition, now its row: no ACSL of its own, and
under Frama-C, Frama-C's `<string.h>`.

**Counts left behind.** VERIFY-084 made compare.h's order a 27th unit,
proved at x86_64 and at the nine models, and gave Eva a 27th program.
`status.md` and `architectures.md` still gave Eva 26 programs, and
`architectures.md`'s "Proved at" 26 units at x86-64 and Cortex-M4 and
the ten units of `core/` alone at the other eight models. The pointer
probe `verification.md` describes runs 26 of the 27 units, all but the
order's: it says so now.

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
MetAcsl's pins, the Metrics pins, and Coq's 52 scripts, which Why3
prints for Coq. The goals WP generates move with RTE, Qed and Why3, and
each pin with them.
