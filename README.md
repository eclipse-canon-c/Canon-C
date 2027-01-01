<p align="center">
  <img src="logo_transparent.png" alt="Canon-C" width="600"/>
</p> 

# Canon-C 

**At a glance:** what is tested, built and proved, and on which targets,
on one page: [`docs/status.md`](docs/status.md).


<!-- Language -->
### Language
![C99](https://img.shields.io/badge/standard-C99-green.svg)
![Usable from C++17](https://img.shields.io/badge/usable%20from-C%2B%2B17-blue.svg)

<!-- Operating systems -->
### Operating systems
![Windows](https://img.shields.io/badge/OS-Windows-blue?logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/OS-Linux-green?logo=linux&logoColor=white)
![macOS](https://img.shields.io/badge/OS-macOS-black?logo=apple&logoColor=white)

<!-- License -->
### License
![License: MIT](https://img.shields.io/badge/License-MIT-blue)
![License: CC0-1.0](https://img.shields.io/badge/License-CC0--1.0-lightgrey)

<!-- Development / Testing -->
### Development & Testing
![GCC](https://img.shields.io/badge/GCC-Dev%2FTest-orange)
![Clang](https://img.shields.io/badge/Clang-Dev%2FTest-orange)
![MSVC](https://img.shields.io/badge/MSVC-Dev%2FTest-orange)
![ASan+UBSan](https://img.shields.io/badge/ASan%2BUBSan-Configurable-lightgrey)
![Valgrind](https://img.shields.io/badge/Valgrind-Configurable-lightgrey)
![Fuzzing](https://img.shields.io/badge/Fuzzing-Configurable-lightgrey)

<!-- Static Analysis -->
### Static Analysis
[![clang-tidy](https://img.shields.io/badge/clang--tidy-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![Cppcheck](https://img.shields.io/badge/Cppcheck-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![GCC -fanalyzer](https://img.shields.io/badge/GCC%20--fanalyzer-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![MSVC /analyze](https://img.shields.io/badge/MSVC%20%2Fanalyze-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![Clang Static Analyzer](https://img.shields.io/badge/Clang%20Static%20Analyzer-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![CodeQL](https://img.shields.io/badge/CodeQL-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/codeql.yml)
![Polyspace](https://img.shields.io/badge/Polyspace-planned-lightgrey)
![LDRA](https://img.shields.io/badge/LDRA-planned-lightgrey)
![Astrée](https://img.shields.io/badge/Astr%C3%A9e-planned-lightgrey)
![Coverity](https://img.shields.io/badge/Coverity-planned-lightgrey)
![PVS-Studio](https://img.shields.io/badge/PVS--Studio-planned-lightgrey)
![SonarQube](https://img.shields.io/badge/SonarQube-planned-lightgrey)
![Infer](https://img.shields.io/badge/Infer-planned-lightgrey)
![Perforce QAC](https://img.shields.io/badge/Perforce%20QAC-planned-lightgrey)
![Klocwork](https://img.shields.io/badge/Klocwork-planned-lightgrey)

<!-- Guidelines -->
### Guidelines
[![MISRA C:2012](https://img.shields.io/badge/MISRA%20C%3A2012-Cppcheck%20addon-green)](docs/misra-campaign.md)
[![AUTOSAR Classic](https://img.shields.io/badge/AUTOSAR%20Classic-adapter-green)](docs/autosar-classic.md)
[![CERT C / CWE](https://img.shields.io/badge/CERT%20C%20%2F%20CWE-clang--tidy-green)](docs/cert-cwe.md)
[![NASA PoT](https://img.shields.io/badge/NASA%20PoT-assessed-green)](docs/power-of-ten.md)

<!-- Formal Verification & Timing Analysis -->
### Formal Verification & Timing Analysis
[![MC/DC](https://img.shields.io/badge/MC--DC-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
![WCET](https://img.shields.io/badge/WCET-Configurable-lightgrey)

<!-- Tools for Formal Verification & Timing Analysis -->
### Tools for Formal Verification & Timing Analysis
[![Frama-C WP](https://img.shields.io/badge/Frama--C%20WP-CI-green)](.github/workflows/README.md)
[![Eva](https://img.shields.io/badge/Eva-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/eva.yml)
[![Frama-C Metrics](https://img.shields.io/badge/Frama--C%20Metrics-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/platforms.yml)
[![Frama-C MdR](https://img.shields.io/badge/Frama--C%20MdR-code%20scanning-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/eva.yml)
[![Frama-C E-ACSL](https://img.shields.io/badge/Frama--C%20E--ACSL-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/eva.yml)
[![Frama-C Aorai](https://img.shields.io/badge/Frama--C%20Aorai-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/eva.yml)
[![Frama-C MetAcsl](https://img.shields.io/badge/Frama--C%20MetAcsl-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/metacsl.yml)
[![Why3](https://img.shields.io/badge/Why3-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/prover-agreement.yml)
[![Alt-Ergo](https://img.shields.io/badge/Alt--Ergo-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/prover-agreement.yml)
[![Z3](https://img.shields.io/badge/Z3-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/prover-agreement.yml)
[![CVC5](https://img.shields.io/badge/CVC5-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/prover-agreement.yml)
[![Coq](https://img.shields.io/badge/Coq-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/coq.yml)
[![CompCert](https://img.shields.io/badge/CompCert-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/analysis.yml)
[![CBMC](https://img.shields.io/badge/CBMC-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/cbmc.yml)
[![CPAchecker](https://img.shields.io/badge/CPAchecker-CI-green)](https://github.com/eclipse-canon-c/Canon-C/actions/workflows/cpachecker.yml)
![aiT](https://img.shields.io/badge/aiT-Configurable-lightgrey)

<!-- Production / Certification -->
### Production & Certification
![DO-178C Level C/D](https://img.shields.io/badge/DO--178C-Configurable-lightblue)
![ISO26262 ASIL C/B](https://img.shields.io/badge/ISO26262-Configurable-lightblue)
![IEC 62304](https://img.shields.io/badge/IEC62304-Configurable-lightblue)
![EN 50716](https://img.shields.io/badge/EN50716-Configurable-lightblue)
![IEC 60880](https://img.shields.io/badge/IEC60880-Configurable-lightblue)
![IEC 62138](https://img.shields.io/badge/IEC62138-Configurable-lightblue)
![IEC 61508 SIL2](https://img.shields.io/badge/IEC61508%20SIL2-Configurable-lightblue)
![ECSS-E-ST-40C](https://img.shields.io/badge/ECSS--E--ST--40C-Configurable-lightblue)

> "CI" badges name what CI runs on every push that touches what it checks;
> each links to its workflow, whose page shows the last result, but Frama-C
> WP's, which runs in several workflows, links to the workflow map. Why3 and
> the three provers run in every proof job; their badges link to the one
> that runs each prover alone. CompCert's jobs are informational: their
> results block nothing. GCC's, MSVC's and Clang's analyzers run on every
> test, and each of their findings is pinned and argued: a new one fails
> the job (VERIFY-156, VERIFY-157, VERIFY-159, VERIFY-160).
>
> "Planned" badges name tools the project plans to run on Canon-C; none
> has run yet.
>
> "Configurable" badges name tools and standards you can use Canon-C with.
> They are not CI results and not certifications — what CI checks, and what
> its proofs rest on, is in `docs/verification.md`. EN 50716 (CENELEC,
> 2023) is the railway software standard, in place of EN 50128 and EN
> 50657. IEC 60880 and IEC 62138 cover the software of a nuclear power
> plant's instrumentation and control systems important to safety, the
> first for category A functions, the second for categories B and C.
>
> "Guidelines" badges name a guideline and what Canon-C does about it, each
> linking to the document that says so. MISRA C:2012: CI checks the library
> with Cppcheck's MISRA addon, which is not a qualified checker, and every
> finding it reports is pinned and argued. AUTOSAR Classic: an adapter,
> checked in CI against stand-ins for the AUTOSAR headers. CERT C / CWE:
> clang-tidy's CERT C checks, run in CI on the library's code, with their
> map to CWE. None is a certification.

---

## Table of Contents

1. [Motivation](#motivation)
2. [IMPORTANT](#important)
3. [Dependency Rule (Strict)](#dependency-rule-strict)
4. [Design Philosophy](#design-philosophy)
5. [Getting Started](#getting-started)
    - [1. core/primitives/ — Foundations](#1-coreprimitives--foundations)
    - [2. core/ — Core memory & ownership](#2-core--core-memory--ownership)
    - [3. semantics/ — Explicit semantic types](#3-semantics--explicit-semantic-types)
    - [4. data/ — Fixed-capacity collections](#4-data--fixed-capacity-collections)
    - [5. data/convenience/ — Ergonomic collections](#5-dataconvenience--ergonomic-collections)
    - [6. algo/ — Algorithms on collections](#6-algo--algorithms-on-collections)
    - [7. util/ — Utility modules](#7-util--utility-modules)
6. [Scope](#scope)
7. [Examples](#examples)
8. [Usage](#usage)

---

## Motivation

Over time, I found myself repeatedly re-implementing the same low-level
patterns in C: arenas, error handling, vectors, parsing, file I/O, and
more. Existing libraries either hide allocation, impose heavy frameworks,
rely on implicit conventions, or lack consistency across modules. None
matched my preference for explicit ownership, predictable allocation,
header-only usage, and minimal hidden behavior.

In practice, this meant rewriting the same infrastructure across projects
and re-learning the same informal rules every time.

Canon-C is an attempt to unify these patterns into a small, disciplined,
and composable semantic standard library for C, governed by strict design
principles. The goal is **not to add new functionality**, but to make
program intent visible directly in APIs, so that ownership, lifetime,
failure, and data flow are immediately clear at call sites.

C is fast, portable, and predictable, but its native semantics are
low-level and mechanical. Writing non-trivial programs in C requires
memorizing conventions and boilerplate around memory management,
ownership rules, error handling, and iteration. These details obscure
intent and significantly increase cognitive load.

Modern languages embed these abstractions directly into the language.
While powerful, this often hides behavior, increases semantic complexity,
and reduces transparency. Canon-C takes a different approach: **C itself
remains unchanged. Meaning is added explicitly through libraries, not
syntax.**

The result is a set of semantic building blocks that improve readability,
preserve explicit control, maintain performance, and remain fully
transparent.

The long-term goal is for this taxonomy of C abstractions to become a
**shared standard vocabulary** — a common foundation that allows C
programs to communicate intent clearly, consistently, and safely.

### From shared vocabulary to compositional verification

Making intent explicit at call sites is the immediate benefit. The longer
arc is that the same discipline that makes Canon-C readable also makes it
verifiable, and that the verification effort *composes* — proofs done
once at the substrate are not re-done in every function that uses it.

Most safety-critical C is verified, when it is verified at all, function
by function. An engineer writes ACSL annotations, runs Frama-C,
discharges proof obligations, and moves on. The work scales linearly
with the codebase, which is why formal verification remains rare outside
the deepest specialization tier of the embedded industry.

Canon-C is built around a specific architectural bet: that a small,
formally verified primitive set provides a substrate against which the
calling code's verification burden is meaningfully reduced. Concretely,
when a function is written using verified primitives, three things
happen to its proof obligations:

1. **Runtime-safety obligations travel with the primitives.** Bounds
   checking, overflow detection, null-pointer validity, division-by-zero,
   and invalid-shift checks are discharged once at the substrate. Calling
   code does not re-prove them — it proves it meets the substrate's
   preconditions, which is a smaller and more local obligation.

2. **Functional-correctness obligations are partially reduced.** The
   primitive's postcondition becomes available to the caller as a
   verified fact, so the caller's proofs about its own logic can chain
   through the substrate rather than re-establishing low-level
   properties from scratch.

3. **A predictable, characterized residual remains.** Loop invariants,
   frame conditions over caller-defined state, and functional
   postconditions specific to the caller's logic still need proofs of
   their own. So does a small, named class of obligations that inherits
   WP integer-theory or memory-model limitations from the substrate
   (fixed-width arithmetic, bitwise reasoning, ACSL predicates WP does
   not implement). These replays appear at higher layers under different
   goal names but use the same manual arguments as the substrate, so the
   proof effort reuses across the codebase rather than being duplicated.

This is not a claim that calling code becomes verified for free. The
honest version of the bet is: verified primitives discharge the
runtime-safety obligations of calling code, reduce the
functional-correctness burden, and constrain the residual to a
predictable, documented class of obligations whose manual arguments are
written once and replayed under new goal names at each layer above.

### Verification status

The substrate is not hypothetical. The functions of `core/`, `semantics/`
and `data/`, but for `ownership.h`'s, `data/convenience/`'s and
two of the hashmap's headers, are formally verified using Frama-C WP with
ACSL contracts, and CI enforces the proof state on every push to master
that can change it — any drift in the named residual goals fails the build.
`algo/`'s are too, the order that its sorts leave among what they state. So are
those of `util/`, but for 17 of its 98, which allocate, write to a stream or
take a list of arguments; CBMC checks all of them.

The tools that do the proving (Frama-C, WP, Why3, Alt-Ergo, Z3, CVC5 and,
for twelve goals, Coq), and CBMC, which checks the functions of
`core/primitives/` for every input, but one only MSVC builds, those of
`core/memory.h` on ranges of up to 16 bytes, those of `core/arena.h` for
any arena, those of `core/pool.h` for any pool of up to 32 slots of up to
512 bytes, those of `core/region.h` for any Region, those of
`core/slice.h` on views of up to 16 bytes, those of
`core/ownership.h` for wrappers of `NULL` or of a pointer into an object,
the six of `data/vec/vec.h` whose goals WP leaves unproved, on vectors
of up to 8 elements, an allocation's of any capacity, the combinators
of Option and Result whose goals WP leaves unproved, each a call through
a callback, the twelve of `data/bitset.h` whose goals WP leaves
unproved, on bitsets of up to 192 bits, the nine left in `data/` and
`semantics/` whose goals WP leaves unproved, vec.h's byte view and six
of the priority queue's typed functions, and `algo/`'s functions on arrays
of up to 5 elements, and CPAchecker, which checks
CBMC's harnesses of `core/` again by other methods and holds 285 of the
442 runs CBMC verifies there true, are trusted, not themselves proved.
`docs/verification.md` ("The proved configuration") lists what each proof
rests on, and the tools that are themselves verified, of which CI uses
CompCert. `docs/for-future.md` lists what was checked and waits, with why:
Verasco, SparrowBerry, foundational verification (issue #12) and others.

For current numbers, see:

- **`docs/verification.md`** — per-header proof obligation counts,
  prover breakdowns, manually discharged goals with their proof
  arguments, and reproduction commands.
- **`docs/deviations.md`** — every unproved goal documented by ID, with
  category, rationale, and mitigation.
- **`docs/traceability.md`** — what checks each header: its tests, its
  coverage (MC/DC), its proofs, and the argument for each goal and each
  outcome that is left; made by a script and held to CI's pins.
- **`docs/history.md`** — what was done, and when, a line for each record.
- **`docs/thread-safety.md`** — the concurrency contract. Canon-C is a
  single-threaded library with exactly one global mutable object; this
  states what a caller with threads of their own must do, and is explicit
  that none of it is proved — WP has no concurrency model. Two of its
  statements are tested: the lifetime tokens' uniqueness across threads, and
  what threads on four cores share through ThreadX (VERIFY-343).
- **`docs/misra-campaign.md`** — what the MISRA C:2012 findings mean
  and what they do not. Read this one first if you are evaluating the
  evidence rather than looking up a specific finding: it explains why the
  headline reduction cannot be read as a defect count, separates the two
  real defects the campaign found from the classification work that made up
  most of the number, and states which of the remaining findings are worth
  acting on and which are not.
- **`docs/code-size.md`** — what each header costs in flash on Cortex-M0+,
  Cortex-M4 and RISC-V RV32, with the run-time checks on and off, and in
  the work it gives the compiler, measured in CI (VERIFY-070).
- **`docs/stack-use.md`** — how much stack a call needs on the same three
  targets, each header's most; that no function calls itself; and what to add
  for your own callbacks and the C library (VERIFY-425).
- **`docs/implementation-defined.md`** — what Canon-C needs of the C
  implementation beyond what C guarantees: how pointers convert to
  integers, how `#include "..."` searches, IEEE 754 floating point, and the
  rest of C99's list, each relied on, not relied on, or passed on to the
  program, with what checks it (MISRA C:2012 Directive 1.1, VERIFY-071).
- **`docs/autosar-classic.md`** — Canon-C in an AUTOSAR Classic build: the
  opt-in adapter `integrations/autosar/canon_autosar.h`, which checks the
  platform's types against Canon-C's, converts `Error` and `bool` to
  `Std_ReturnType` and `boolean`, and reports a failed contract check to the
  Default Error Tracer before the project's safe state; and what Canon-C
  does not do there (VERIFY-075).
- **`docs/threadx/`** — Canon-C in an Eclipse ThreadX application: the
  opt-in adapter `integrations/threadx/canon_threadx.h`, which reads each
  status ThreadX returns as an `Error`, `ERR_TIMEOUT` where a wait ran out,
  passes a call ThreadX refuses as wrong to the contract handler, puts
  Canon-C's arenas on byte pools, and stops the thread whose check failed,
  or, where one fails outside a thread, everything; tested against ThreadX
  itself on its Linux port and, under QEMU, on its ports for the Cortex-M0,
  M4, M7, M33 and M55, the Cortex-R5 and R52, and 32-bit and 64-bit RISC-V,
  and on those for several cores, Linux's and the Cortex-A9's, and on its
  Windows ports with Visual C++, and read there by the library's static
  analyzers, MISRA C:2012's among them, with two example programs (VERIFY-320
  to VERIFY-327, VERIFY-332, VERIFY-341, VERIFY-343, VERIFY-345).
- **`docs/cert-cwe.md`** — CERT C: the 19 clang-tidy checks CI runs on the
  library's code, each mapped to its CERT guideline, ISO/IEC TS 17961 and
  CWE as CERT gives them, what they found, and what is not checked
  (VERIFY-077).

All currently unproved goals resist Alt-Ergo, Z3 and CVC5 at a 120-second
timeout, or a longer one, and are pinned in their CI jobs, and each is listed
in `docs/deviations.md` under a block that argues it holds for every call the
contracts admit. Until VERIFY-040, five clauses whose value C leaves undefined
at some admitted calls were among them: four stated by pointer order across
objects, and one about a struct exchange whose operands may overlap.
VERIFY-040 restated those contracts, and since its round 2 (CI #1375) no such
goal is unproved. The record coverage job fails a push that leaves a pinned
goal unlisted. Most blocks name the verifier's obstacle, among them
fixed-width arithmetic that ACSL states over unbounded integers, bit-level
identities, ACSL predicates WP does not implement (`\dangling`, `\fresh`,
`\freeable`, `\valid_function`), and bytes written through one type and read
through another. Three blocks name the specification's: a clause the code
establishes and the contract omits, a loop in a macro body that carries no
annotations, and what a cleanup hook behind a pointer must keep, which no ACSL
clause can state. Two more did until VERIFY-040 restated the contracts they
named: a predicate stated by pointer order across objects, and a struct
exchange whose operands may overlap. Goals found false for some call the
contracts admitted were specification defects, not residuals, and were
repaired (VERIFY-039 in `docs/deviations.md`).

One block was wrong: hashmap's probe distance bound (VERIFY-055). After
the unit was enforced, a review found a defect in `hashmap_remove`: on a
map with every slot occupied, which only capacities 1 and 2 allow, it left
its last slot occupied. Six of the block's goals were false through it,
and the argument for the other seven was wrong. VERIFY-056 fixed the code
and stated the loop invariant the argument lacked: nine of the goals are
proved, the block is retired, and the four frame goals left are filed
under a block of their own. Those four were read at VERIFY-184 and are
proved since VERIFY-187: each loop's frame counts the slots at the
function's entry.

The proofs cover the code as Frama-C sees it, which is close to a
shipped build but not the same. They are made at Frama-C's x86_64 machine
model, and the ten core/ units, and the order of compare.h's comparators,
also at nine more: Cortex-M4, 32-bit Arm, RV32 and RV64, AArch64,
big-endian 32-bit PowerPC and LLP64 (arena.h also at `gcc_x86_32`); the
sixteen units of semantics/ and data/ also at Cortex-M4 (on their pins
since VERIFY-212), and the units below Tier 1 at MSP430X's 16-bit small
model (VERIFY-197); elsewhere the library is tested or compiled, not
proved.
They
compile the run-time `require` and `ensure` checks out, and take the
portable fallbacks of `checked.h` and `bits.h`, where a GCC or Clang
build uses compiler builtins unless
`-DCANON_CHECKED_FORCE_FALLBACK` and `-DCANON_BITS_FORCE_FALLBACK` are set
(an MSVC build takes checked.h's fallback and, at x64, bits.h's MSVC
intrinsics but for the population count, whose `__popcnt64` gives
unpredictable results on a processor without POPCNT (VERIFY-182); at
32-bit x86, which lacks them, and at ARM64, bits.h's fallback
throughout).
The coverage job sets both flags, so MC/DC is measured on the proved
paths; the CompCert jobs set both and keep the checks on, and at x86-64
`compcert` builds the tests without them too (VERIFY-144); the `tcc`
job's TinyCC, which defines no `__GNUC__`, takes both fallbacks with the
checks on (VERIFY-263); the GCC and Clang default, sanitizer and fuzz
builds use the builtins.
`docs/verification.md`, "The proved configuration", lists the known
differences, the tools the proofs trust, and which run-time errors they
check and which they do not.

### Translation table

For the construct-by-construct mapping — the raw C you wrote and the safe
Canon-C form that replaces it — see [`CHEATSHEET.md`](CHEATSHEET.md). It is
organized by C construct, each of the 51 in its table with an entry, and
opens with a table that goes the other way, from what you need to the
header and the entry that shows it. `17 · README examples` compiles each of
its SAFE forms with the headers its entry names (VERIFY-318, VERIFY-319),
and checks that every public header is in the second table (VERIFY-352).

When a construct is written using only these replacements, its
verification reduces to discharging its specification-specific
obligations (loop invariants, caller-state frame conditions, functional
postconditions) over a verified substrate, plus a bounded set of
inherited residuals whose manual arguments are reused from the
substrate's deviations record.

### Three usage patterns

Canon-C is designed to be useful across a range of adoption depths.

**Verification-grade composition.** Code that will be formally verified
end-to-end — typical for the deepest certification tiers (DO-178C Level A
and B, ISO 26262 ASIL D, IEC 62304 Class C). These users adopt the strict
discipline and benefit most from the compositional verification approach.
The substrate's verified primitives, the deviations record, and the CI
enforcement of named residuals are directly reusable as certification
evidence.

**Disciplined embedded development.** Code that uses Canon-C's
conventions — `Result` for errors, ownership annotations, fixed-capacity
collections, contract-checked preconditions — without committing to
whole-program formal verification. Typical for ASIL B/C automotive,
IEC 62304 Class B medical, and industrial control work. These users get
runtime safety improvements and audit traceability without the full
proof discharge cost.

**Selective adoption.** Code that uses individual Canon-C modules for
specific benefits — `checked.h` for overflow safety, `slice.h` for bounds
checking, `arena.h` for predictable allocation — without adopting the
full convention set.

The same library serves all three. The strict discipline is an option
for code that needs it, not a requirement for using Canon-C.

### What about compile-time ownership enforcement?

A reasonable question after reading the ownership annotations
(`owned()`, `borrowed()`, `moved()`, `dropped()`) is whether Canon-C
provides a build flag that promotes them from documentation to
compiler-enforced types — something like `CANON_OWNERSHIP_STRICT`
that would catch owned-vs-borrowed mismatches at compile time across
the whole project.

It does not, and it deliberately does not. C99 lacks the language
machinery needed to make this work cleanly at the annotation level:
no move semantics to mark a variable invalid after `consume(x)`, no
way to forbid copies of an "owned" struct, no flow-sensitive type
checking. Any project-wide build flag attempting full enforcement
would either break the visible `Type*` notation, force every
declaration into a wrapper-and-unwrap dance, or silently allow the
exact mistakes it claims to prevent. None of those outcomes survive
Canon-C's design philosophy ("if behavior cannot be understood by
reading the header, it does not belong").

What Canon-C provides instead:

1. **`DEFINE_OWNED(T)` and `DEFINE_BORROWED(T)`** in `core/ownership.h`
   generate distinct wrapper struct types per type, opt-in. The
   compiler refuses to pass `owned_Arena` where `borrowed_Arena` is
   expected — real compile-time enforcement at API boundaries, with
   no build flag required. Use this for the types where the cost of
   the wrap/unwrap ceremony is worth catching mismatches at compile
   time.

2. **External static analyzers** for everything the C type system
   cannot express: use-after-move, double-drop, lifetime parameters
   across function calls, ownership flow through pointer aliases.
   Tools like Frama-C, Polyspace, and LDRA do dataflow analysis on
   the same source code Canon-C ships, reading the lowercase
   annotations (`owned()`, `borrowed()`, etc.) as ACSL contracts or
   tool-specific markers. This is the route certification users
   already take for the substrate verification described above; the
   same toolchain extends naturally to ownership flow analysis at the
   application layer.

The full rationale — the C99 limits, the design paths considered, why
each one breaks something — is recorded in `docs/design-decisions.md`
(OWN-001..003). The short version is that `DEFINE_OWNED` covers the 
type-distinction case the C99 type system can enforce, and static analyzers
cover everything beyond it. The two together are the answer.

### Open empirical question

Canon-C's working hypothesis is that most safety-critical embedded code
above the substrate can be expressed compositionally — using only the
primitives in the translation table — with a residual proof effort that
scales sub-linearly in the codebase rather than linearly. Two things
remain to be measured against real industrial codebases:

1. **What fraction of typical safety-critical application-layer code is
   expressible without imperative escape hatches?** The current working
   estimate is 70-85%, with the remainder requiring escape hatches for
   state machines with non-trivial transitions, hardware register
   manipulation, and performance-critical inner loops. This estimate is
   provisional.

2. **How does the inherited residual scale across layers?** The
   substrate's unproved goals re-emit at higher layers under different
   goal names whenever calling code touches the same WP-resistant
   patterns. Early evidence from ptr.h verifying against checked.h
   (where some ptr.h residuals are direct replays of checked.h's
   residuals — see `docs/deviations.md`, VERIFY-006 category 1)
   suggests the inheritance is bounded and predictable, but the scaling
   behavior over a full application codebase is not yet measured.

Refining both estimates against real workloads is part of the project's
roadmap.

---

Canon-C is licensed under **MIT** for human-authored content, with
substantially AI-generated portions additionally dedicated to the public
domain under **CC0-1.0**. See `LICENSE` for the full text of both
licenses, `AI-USAGE.md` for details on AI tool usage, and individual
file headers for per-file licensing.

> Canon-C is header-only and permissively licensed. There is no copyleft
> obligation when using Canon-C in your project — commercial or
> non-commercial, modified or unmodified.

---

## IMPORTANT

**Feedback requested on:**

1. Does this categorization make sense?
2. Are things in the right layers?
3. What’s missing or wrong?

## Authorship and tool use

Canon-C is a single-author project developed as a human-directed
collaboration with AI coding assistants. AI assistance is extensive
across the codebase — it was used to produce text for the C
implementation, the ACSL annotations, the test code, deviation
arguments, and documentation.

What is human-authored is the judgment exercised throughout: the
architectural design and layering, the scope of the library, the
API surface and its contracts, the verification approach, the
deviation classifications, and decisions about which AI-produced
output is kept, modified, or rejected. AI-produced text is in the
repository only because I reviewed it, judged it correct, and chose
to include it. I am accountable for every line in the codebase
regardless of how it was first produced.

The implementations are tested end-to-end, the verification runs
on real CI with real Frama-C and SMT provers, and the proofs are
real.

For detailed disclosure, including the tools used and the licensing
model, see `AI-USAGE.md`. The codebase is licensed under MIT for
human-authored content (including the engineering and editorial
judgment expressed throughout) with AI-generated portions
additionally dedicated to the public domain under CC0-1.0, in
accordance with the Eclipse Foundation's generative AI guidelines.

---

## Dependency Rule (Strict)

Canonical layer order:

core/ → semantics/ → data/ → algo/ → util/

**Rules:**

- Modules are organized by **semantic depth**, not feature count. Lower layers define unavoidable mechanics; higher layers build meaning on top.
- Lower ( The lowest is "core" ) layers may be used by higher ( The highest is "util" ) layers, but **upward or circular dependencies are strictly forbidden**.
- Each module must be independently usable.
  
This ensures **explicitness** and prevents hidden behaviors or fragile dependencies.

---

## Design Philosophy

- Everything is optional
- Everything is explicit
- No forced hidden allocation
- No forced implicit ownership
- No forced global state
- No forced framework coupling
- No forced require runtime
- Works in **plain C99**, and builds and passes its tests under C11, C17 and C23 too (CI)
- Usable from **C++17 and later** as it is: the same headers, and no C++ library on top (CI)
- Convenience macros requiring GNU C or C23 are optional (disable with `#define CANON_NO_GNU_EXTENSIONS`)
- No clever tricks

> If behavior cannot be understood by reading the header, it does not belong.
> Abstractions must **clarify behavior, not conceal it**.

---

## Getting Started

Canon-C is organized into **strict layers**, from low-level mechanics to high-level convenience modules.  
To get the most out of the library, explore layers **in order**.

---

### 1. `core/primitives/` — Foundations

This is the **bedrock of Canon-C**:

- Fixed-width types (`u8`, `usize`, `isize`, etc.)
- Compile-time numeric limits & alignment constants
- Pointer arithmetic and alignment utilities
- Overflow-checked arithmetic
- Saturating arithmetic: add, subtract and multiply, clamped to the type's range, for every integer width (`saturating.h`)
- Bit manipulation, on compiler builtins with portable fallbacks (`bits.h`)
- Three-way comparators for the primitive types (`compare.h`)
- Lifetime token types shared across owning modules
- Min/max/clamp helpers
- Explicit contracts and assertions (`require_msg`, `ensure_msg`)
- The C library's `memcpy`, `memmove`, `memset`, `memcmp` and `strlen`, from `<string.h>` or, in a freestanding build, from the environment (`memops.h`)

**Goal:** Understand primitive building blocks of memory, arithmetic, and pointer safety.

---

### 2. `core/` — Core memory & ownership

Builds on primitives for **fundamental memory management**:

- Linear bump allocator (`arena.h`)
- Fixed-size object pools (`pool.h`)
- Slice views (`slice.h`) and region-based lifetimes (`region.h`)
- Scope-bound defer for cleanup pairing (`scope.h`)
- Ownership and borrowing annotations (`ownership.h`)
- Low-level memory utilities (`memory.h`)

**Goal:** Learn to safely allocate, manage, and access memory with explicit ownership.

---

### 3. `semantics/` — Explicit semantic types

Higher-level abstractions for **safer programming**:

- `Option<T>` (`option/`) — presence/absence semantics
- `Result<T,E>` (`result/`) — success/failure handling
- Borrowed views (`borrow.h`) — non-owning references
- Structured diagnostics (`diag.h`) — contextual error reporting

**Goal:** Introduce **explicit semantic meaning** to data and operations.

---

### 4. `data/` — Fixed-capacity collections

Bounded, **caller-owned containers**:

- Typed vectors (`vec/`), double-ended queues (`deque/`)
- Fixed-size arrays, stacks, queues, priority queues
- Hashmaps, bitsets, ranges, string builders

**Goal:** Work with structured data safely and predictably **without hidden allocations**.

---

### 5. `data/convenience/` — Ergonomic collections

Optional modules for **ease-of-use**:

- Auto-growing vectors (`dynvec`), small-buffer vectors (`smallvec`)
- Auto-growing string builders (`dynstring`)

**Goal:** Simplify common tasks while understanding trade-offs (hidden allocations, growth logic).

---

### 6. `algo/` — Algorithms on collections

Generic and typed reusable algorithms, each implemented as a modular
5-file architecture (consistent with `data/` and `semantics/` layers):

- Transformation (`map/`), filtering (`filter/`), folding (`fold/`), searching (`search/`)
- Sorting (`sort/`), reversing (`reverse/`), uniqueness (`unique/`)
- Predicate checks (`any_all/`), element location (`find/`)

Eight of the nine modules provide three levels of use:
- **Generic** — `void*` + function pointer interface, works on any type
- **Typed macro** — the generic level, told the element's type: the compiler
  checks the arrays given against it
- **Typed instantiation** — `DEFINE_ALGO_X(type)` makes functions that take a
  `slice_type`, whose arguments the compiler checks as any function's

`fold/` is the exception: the accumulator type and element type are both
caller-determined and may differ, so a generic `void*`-based function
would require unsafe function pointer casts. Instead, fold provides
macro-based operations at Levels 1 and 2 (`ALGO_FOLD`, `ALGO_FOLD_RESULT`)
and typed slice functions at Level 3 (`DEFINE_ALGO_FOLD`). The deviation
is documented in `fold.h`.

`map/` transforms one slice into another, whose type may differ
(`DEFINE_ALGO_MAP`), or a slice in place (`DEFINE_ALGO_MAP_INPLACE`).

Every function given to `algo/` receives the caller's context, `void* ctx`,
and none is cast on its way: the compiler checks its type. An empty array may
be `NULL`. An index that may not be there is an `option_usize`. An element may
have any size, and a sequence can be filtered in place.

**Goal:** Apply operations to collections **predictably and generically**,
with opt-in typed instantiation for cases where full type visibility matters.

---

### 7. `util/` — Utility modules

Convenience utilities for **Canon-C codebases** — not standalone replacements
for specialized libraries. These modules exist to prevent convention mismatch
at the boundary where `algo/` ends and application code begins. They follow
the same ownership and lifetime conventions as the rest of Canon-C: what can
fail in more than one way returns a `Result` that says why, what can fail in
one an `Option` or a `bool`; memory is the caller's, a buffer or an arena, but
for the `cstr_alloc_*` functions, which take it from the heap and say so.

- Strings: `cstr_*` functions for C strings (`str.h`), `str_*` functions for
  `str_t`, `core/slice.h`'s text with its length (`str_view.h`,
  `str_split.h`, `str_join.h`), and interning (`intern.h`)
- Logging: `log.h`, `log_macros.h`
- File I/O, reading numbers from text (`parse.h`), random number generation,
  timing
- CRCs: thirteen standard ones, each named as the CRC catalogue names it, AUTOSAR's seven among them, computed bit by bit with no table (`crc.h`)

**Goal:** Extend Canon-C's conventions — explicit ownership, `Result`-based
errors, arena-backed allocation — into application-level utility code.
For production logging, use `zlog`. For everything else, `util/` removes
the seam between Canon-C's lower layers and the rest of your codebase.



## Scope

Canon-C covers exactly what is needed to write explicit, ownership-aware C programs
without reaching for a larger framework. Every module exists because the pattern
it encodes recurs across real programs and has no good idiomatic C equivalent.

Nothing was added speculatively. The cutoff rule is simple: if a module can be
built cleanly from existing layers using Canon-C's own primitives, it doesn't
need to live here — the user writes it. If the absence of a module forces every
downstream user to re-invent the same unsafe boilerplate, it belongs.

Canon-C stops at the boundary where general-purpose utility ends and
application-specific concerns begin. Concretely, all things that are not covered are listed below . These domains are large, platform-specific,
and opinionated in ways that don't belong in a vocabulary library — and they're
already covered by libraries that specialize in exactly that.

For what Canon-C intentionally omits, established C libraries exist:

---

**Networking / async I/O**
- `libuv` — cross-platform async I/O and event loop, the industry standard for
  non-blocking network programming in C. Battle-tested across Windows, Linux,
  and macOS. Used as the runtime underneath Node.js.
- `lwIP` — lightweight TCP/IP stack for embedded systems with constrained memory.
  Use when libuv's hosted runtime assumptions are too heavy for your target.

**GUI / graphics**
- `raylib` — immediate mode graphics, input, audio, and windowing in a single
  library. Zero external dependencies, builds on Windows, Linux, macOS, and
  compiles through Emscripten for WebAssembly. The closest in philosophy to
  Canon-C among GUI libraries — explicit, minimal, no hidden framework.
  Use for games, simulations, tools, and visualizers.
- `nuklear` — single-header immediate mode GUI in pure C99. No dependencies,
  no state machine, no heap allocation by default. Renders through a backend
  you provide (raylib, SDL2, OpenGL). Use when you need a lightweight debug
  or tool UI without pulling in a full GUI framework.
- `SDL2` — cross-platform window creation, input, audio, and 2D rendering.
  Lower level than raylib — you bring your own rendering pipeline. Use when
  you need fine-grained control over the graphics stack or are integrating
  with an existing renderer.
- `lvgl` — embedded GUI library designed for microcontrollers and displays
  with constrained memory. Runs on bare-metal, FreeRTOS, and Zephyr. No
  operating system required. Use for industrial HMIs, IoT devices, and any
  embedded target with a display.

**Threading / concurrency**
- `pthreads` — POSIX standard threading API. Available natively on Linux and macOS.
  No external dependency needed on Unix-like systems.
- `TinyCThread` — portable implementation of the C11 threads API in two files.
  No external dependencies. Use when you need cross-platform threading including
  Windows without pulling in a larger framework.
- `C11 <threads.h>` — if your compiler fully supports C11, the standard threading
  API is available directly with no library needed.
- `liblfds` — portable lock-free data structures (queues, stacks, hash tables,
  ring buffers, freelists) in C89 with no external dependencies. License is
  effectively whatever you want — the author grants any popular license on
  request and places the code in the public domain. Performs no allocations
  of its own, works with stack/heap/shared memory/NUMA, compiles on bare and
  freestanding C89 implementations including kernel mode. Used in production
  by AT&T, Red Hat, and Xen. Philosophically the closest match to Canon-C
  among lock-free libraries — header-only, no hidden allocation, no global
  state. Use for SPSC/MPSC queues between pinned threads where mutex-based
  synchronization adds unacceptable contention or jitter (real-time audio,
  telemetry pipelines, game loops, packet processing).
- `Concurrency Kit (ck)` — broader concurrency primitives including lock-free
  data structures, RCU, and epoch-based memory reclamation. BSD-licensed,
  used in production at companies running latency-sensitive infrastructure.
  Heavier than liblfds but more complete. Use when you need RCU or
  hazard-pointer semantics in addition to lock-free containers.

**High-resolution timing**
- Platform primitives are usually the right answer here — no library required.
  Use `clock_gettime(CLOCK_MONOTONIC_RAW)` on Linux, `mach_absolute_time()`
  on macOS, `QueryPerformanceCounter` on Windows, and `__rdtsc()` / `__rdtscp()`
  for cycle-level timing on x86. Beware TSC invariance, frequency scaling,
  CPU migration, and the cost of `rdtsc` itself. Useful for profiling,
  benchmarking, game loops, animation timing, and any workload where event
  timestamps drive correctness.

**Serialization**
- `cJSON` — ultralightweight JSON parser and emitter in ANSI C. Single file, MIT
  license. Widely used in embedded and systems projects.
- `yyjson` — fastest JSON library in C. Use when performance matters and cJSON
  is the bottleneck.
- `mpack` — MessagePack for C. Use when binary serialization is needed over JSON:
  smaller payloads, faster parsing, schema-driven.
- `EverParse` — generates C parsers and validators for binary formats from a
  description of the format, each proved in F* to be memory-safe and to accept
  exactly what the description allows. Use when the input is untrusted: network
  packets, files, messages between devices.
- `miniz` — single-file deflate/inflate and ZIP compression. Use for compressing
  serialized data or reading and writing ZIP archives.

**Math / numerical computing**
- `cglm` — optimized graphics and general-purpose math (vectors, matrices,
  quaternions, transforms) in pure C99. Header-only, SIMD-accelerated where
  available, no dependencies. Fully cross-platform. Use for 3D transforms,
  physics, coordinate geometry, and any linear algebra that fits the graphics
  math model.
- `CMSIS-DSP` — ARM's official digital signal processing library for Cortex-M
  targets. Fixed-point and floating-point FFT, filters, matrix operations,
  statistics. Use on ARM embedded targets doing signal processing, sensor
  fusion, or control loops.
- `libfixmath` — portable fixed-point arithmetic (Q16.16) in pure C. No
  floating-point unit required, no dependencies. Fully cross-platform. Use
  on embedded targets without an FPU where `<math.h>` operations are
  prohibitively slow or unavailable.
- `libdecnumber` — IBM's reference implementation of IEEE 754-2008 decimal
  floating-point. Used internally by GCC. Portable C, permissive license.
  Use whenever exact decimal arithmetic matters — monetary values, billing,
  metering, accounting, or any domain where binary floating-point rounding
  errors are unacceptable.
- `Intel Decimal Floating-Point Math Library` — Intel's BID (Binary Integer
  Decimal) implementation. Faster than libdecnumber on x86, BSD-licensed.
  Use as a drop-in performance upgrade when libdecnumber is the bottleneck
  and the target is x86.
- `GSL (GNU Scientific Library)` — comprehensive scientific computing
  library: statistics, distributions, linear algebra, optimization, root
  finding, Monte Carlo, ODE solvers. GPL-licensed (a real constraint for
  proprietary codebases — verify license compatibility before adopting).
  Use for statistical analysis, numerical methods, and quantitative work
  where breadth of functions matters more than the last cycle of performance.
- `Cephes` — public domain library of special mathematical functions
  (gamma, error function, Bessel, elliptic integrals, statistical
  distributions). The numerical foundation many other libraries derive
  from. Use when GSL's license is a problem or when you need only special
  functions without the full GSL footprint.

**Hashing (non-cryptographic)**
- `xxHash` — extremely fast general-purpose hash. Use for checksums, data
  fingerprinting, or hash tables where security is not a concern.
- `SipHash` — hash-flooding resistant hash function. Recommended for string keys
  in Canon-C's hashmap — prevents algorithmic complexity attacks when keys are
  user-controlled input.

**Cryptography**
- `monocypher` — minimal cryptographic library, single C file, zero allocation,
  no global state. Covers ChaCha20, Poly1305, Blake2, Argon2, Ed25519. The
  closest in philosophy to Canon-C among crypto libraries.
- `libsodium` — higher-level cryptographic API, widely known and battle-tested.
  Heavier than monocypher and manages its own initialization, but more familiar
  to most developers.
- `HACL*` — cryptographic algorithms in portable C, generated from F* code
  proved memory-safe and correct against its specification. Use when the proof
  matters more than a small, ready-made API.

**Testing**
- `Unity` — the most widely used unit testing framework in embedded and C99
  projects. Simple assertion macros, no dynamic allocation, minimal setup.
- `Criterion` — modern testing framework with automatic test discovery and no
  boilerplate. Better suited for desktop targets where a richer test runner
  is acceptable.
- `greatest` — single header, public domain. Use when you want zero friction
  and no framework overhead at all.

**Logging**
- `zlog` — for production systems requiring async, multi-target, or
  runtime-configurable logging. Canon-C's `log.h` covers the common case —
  reach for zlog only when you need to write to multiple sinks simultaneously,
  change log levels at runtime without recompiling, or need buffered async
  writes in high-throughput systems.

**Database / storage**
- `SQLite` — the universal embedded relational database. Zero configuration,
  single file, battle-tested. Use when your data has relational structure or
  you need SQL query capability.
- `LMDB` — memory-mapped key-value store. Extremely clean C API, no hidden
  allocation, ACID transactions. Use when you need fast persistent storage
  without the overhead of a full relational database.

**Embedded / bare-metal**
- `FreeRTOS` — the most widely adopted RTOS for constrained microcontrollers.
  Minimal footprint, simple task scheduler, direct hardware control. Use when
  your device has well-defined behavior and you want full architectural control
  with minimal overhead.
- `Zephyr` — full-featured, scalable RTOS managed by the Linux Foundation.
  Built-in drivers, networking, Bluetooth, and security. Use when your project
  needs to scale across hardware revisions, run multiple subsystems, or be
  maintained long-term. Higher learning curve than FreeRTOS but significantly
  more structure.

**WebAssembly**
- `Emscripten` — compiles C and C++ to WebAssembly using LLVM as a drop-in
  replacement for gcc/clang. Output runs in browsers, Node.js, and standalone
  Wasm runtimes. Canon-C's C99 code compiles cleanly through Emscripten
  without modification.

---

> **Integrating external libraries with Canon-C**
>
> These libraries use traditional C API conventions — raw pointers, integer
> error codes, implicit ownership, and occasional global state. They cannot
> be made fully Canon-C-idiomatic, but a thin adapter layer can keep the
> rest of your codebase consistent. How cleanly they integrate depends on
> the library:
>
> **Wrap cleanly** — monocypher, mpack, miniz, xxHash, SipHash, cglm,
> libfixmath, CMSIS-DSP, libdecnumber, Intel BID, Cephes, liblfds.
> Flat API, no global state, buffer-based. Maps directly to Canon-C
> conventions with a thin adapter.
>
> **Wrap partially** — SQLite, LMDB, cJSON, yyjson, libsodium,
> TinyCThread, pthreads, C11 `<threads.h>`, raylib, nuklear, SDL2, zlog,
> GSL, Concurrency Kit.
> Core operations wrap well into `Result<T, Error>` and `owned()`/`borrowed()`.
> Callbacks, domain-specific error codes, global initialization, stateful
> handle lifecycles, or thread entry points create contained mismatches
> that cannot be eliminated, only documented.
>
> **Isolate only** — libuv, FreeRTOS, Zephyr, lwIP, lvgl.
> Callback-driven, tick-driven, or RTOS task models are architecturally
> incompatible with Canon-C's explicit control flow. Contain the mismatch
> behind a single adapter file. Canon-C's lower layers (arena, slice,
> result) remain usable inside these environments — just not as wrappers
> around them.
>
> **Not applicable** — Unity, Criterion, greatest, Emscripten.
> Testing frameworks run at build time, not as runtime dependencies in
> your application. Emscripten is a compiler toolchain, not a linked
> library. These do not require integration adapters.
>
> Canon-C provides the following tools for integration boundaries:
>
> - `core/ownership.h` — annotate adapter functions with `owned()`,
>   `borrowed()`, and `DEFINE_OWNED` to make ownership explicit at the
>   integration point. Wrap external handles like `sqlite3*`, `uv_loop_t*`,
>   or `MDB_env*` with `CANON_DROP` to ensure cleanup is never missed.
>
> - `semantics/result/result.h` — convert integer return codes from SQLite,
>   libsodium, or libuv into `Result<T, Error>` at the adapter boundary.
>   Use `TRY` and `TRY_REMAP` to propagate failures up without boilerplate.
>   For libraries with many domain-specific codes (SQLite has 30+), define
>   a local error enum and instantiate `CANON_RESULT` with it.
>
> - `core/slice.h` / `semantics/borrow.h` — pass Canon-C `bytes_t`,
>   `cbytes_t`, and `borrowed_bytes` directly into buffer-based APIs like
>   mpack, miniz, and LMDB's `MDB_val`. The `{ptr, len}` layout is
>   compatible with most C buffer conventions without copying.
>
> - `core/scope.h` — use `DEFER(cleanup_expr) { body }` to pair acquisition
>   with release for external handles when the work runs to completion.
>   For adapter functions with error-return paths — the common case when
>   wrapping libraries like SQLite or libuv, where almost every API call
>   can fail — use the standard C99 `goto cleanup;` idiom instead. `DEFER`
>   does not fire on `return`, `break`, or outward `goto`, and adapter
>   functions almost always need cleanup on error exits. `DEFER` is
>   Canon-C's contribution (a C99-portable macro for run-to-completion
>   cleanup); `goto cleanup;` is plain C and needs no library support.
>   Canon-C recommends the combination because each tool fits a different
>   shape of function.
>
> - `semantics/diag.h` — attach context to external failures as they
>   propagate. "SQLite failed → while writing record → during sync" with
>   no allocation, using `DIAG_PUSH` and `DIAG_PROPAGATE`.
>
> - `core/arena.h` — some libraries accept custom allocator hooks
>   (SQLite's `sqlite3_config(SQLITE_CONFIG_MALLOC)`, lwIP's `mem_malloc`).
>   Canon-C's arena can back these if you write the adapter, giving you
>   explicit lifetime control over the library's internal allocations.
>
> The pattern is always the same: one thin adapter file per external library,
> using the tools above at the boundary. Everything above the adapter stays
> pure Canon-C. Callback-driven APIs (libuv, FreeRTOS tasks) and libraries
> requiring global initialization (libsodium's `sodium_init()`) cannot be
> fully wrapped — isolate them behind the adapter and contain the convention
> mismatch there.

---

> **Bare-metal and embedded use**
>
> Canon-C has two platform dependencies that require attention on
> bare-metal or RTOS targets: stdio and malloc. A third, a monotonic OS
> clock, is needed only by `util/stopwatch.h` (`QueryPerformanceCounter` on
> Windows, `clock_gettime(CLOCK_MONOTONIC)` elsewhere); it does not
> compile against newlib on bare metal, which provides neither (Tier 2
> below).
>
> CI compiles every other public header, and every test but the
> pthread concurrency test and `stopwatch.h`'s, for Cortex-M0+ and Cortex-M4,
> and Armv8-M's Cortex-M33 and Cortex-M55 (since VERIFY-205), with
> `arm-none-eabi-gcc` and both newlib and picolibc, and for RISC-V
> RV32 and RV64 with picolibc, under the project's warning flags (job
> `embedded`). The hashmap headers, which need a key type defined,
> are compiled through the tests that define one. On Cortex-M0+,
> Cortex-M4, Cortex-M7 (since VERIFY-206), Cortex-M33 and Cortex-M55
> (since VERIFY-303) the tests are also linked and run, under QEMU, at CMake's four build types: with Ubuntu's GCC 13.2 and both C libraries, and
> with the Arm GNU Toolchain's GCC 15.3 and newlib (job `cortex-m`,
> VERIFY-089); `tools/cortexm/pins.txt` names those that do not pass
> there, and why. On bare-metal AArch64 they are built with Ubuntu's
> GCC 13.3 and picolibc for Cortex-A78AE and Cortex-R82, and run under
> QEMU at the four build types (job `aarch64`, VERIFY-099);
> `tools/aarch64/pins.txt` names those that do not pass. On Cortex-R5F
> and Cortex-R52 they are built with Ubuntu's GCC 13.2 and picolibc, and
> run on QEMU's models of the two cores at the four build types (job
> `cortex-r`, VERIFY-113); `tools/cortexr/pins.txt` names those that do
> not pass. On Renesas
> RH850 and RX they are built with GCC 13.3 and newlib 4.4, themselves
> built from Ubuntu's source packages, and run under GDB's V850 and RX
> simulators: RH850 with its FPU and without, the RX600 with its FPU,
> without it, and without it with big-endian data (job `renesas`,
> VERIFY-101, VERIFY-102); `tools/renesas/pins.txt` names those that do
> not pass. On bare-metal 32-bit PowerPC, big-endian, they are built with
> the same GCC and newlib, built for it, and run under GDB's PowerPC
> simulator, with the FPU and without (job `powerpc`, VERIFY-119); the
> same file names those that do not pass. On SPARC LEON3, big-endian, with
> register windows, they are built with the same GCC and newlib, built
> for `sparc-elf`, and run on QEMU's `leon3_generic` at the four build
> types, and on ERC32, SPARC V7, under GDB's simulator of it (job `leon`,
> VERIFY-207, VERIFY-208); `tools/leon/pins.txt` names those that do not
> pass. On MIPS, PIC32MX's M4K, little-endian, and Mongoose-V's R3000,
> MIPS I, big-endian, they are built with the same GCC and newlib, built
> for `mips-elf`, and run on QEMU's `malta` at the four build types,
> through its semihosting (job `mips`, VERIFY-209); `tools/mips/pins.txt`
> names those that do not pass. On ESP8266's Xtensa core, the LX106, they
> are built with Ubuntu's own GCC and picolibc for it, and run on QEMU's
> `sim` machine at the four build types, through its semihosting (job
> `xtensa`, VERIFY-210); `tools/xtensa/pins.txt` names those that do not
> pass. On bare-metal RISC-V, 32-bit and 64-bit (RV32IMAC and RV64IMAC),
> they are built with Ubuntu's GCC and picolibc, and run on QEMU's `virt`
> machine at the four build types, through its semihosting (job `riscv`,
> VERIFY-211); `tools/riscv/pins.txt` names those that do not pass. On
> AVR, an ATmega1284P, they are built with Ubuntu 26.04's avr-gcc 14 and
> avr-libc 2.2 at `-mdouble=64`, and run under simavr at the four build
> types, the tests below Tier 1 (job `avr`, VERIFY-213);
> `tools/avr/pins.txt` names those that do not pass. On WebAssembly,
> `wasm32-wasi`, they are built with Ubuntu's clang 18 and wasi-libc, and
> run under Node.js's WASI at the four build types (job `wasm`,
> VERIFY-266); `tools/wasm/pins.txt` names those that do not pass. On ARC
> (ARCv2 EM and HS, and ARCompact) they are compiled with GCC 13.3 built
> from Ubuntu's source packages (job `arc`, VERIFY-106); GDB and Ubuntu's
> QEMU do not simulate ARC, and at the EM and the HS they run on Synopsys's QEMU
> for ARC, built from its source (job `arc-qemu`, VERIFY-305 to
> VERIFY-307); `tools/arc/pins.txt` names those that do not pass. On
> TriCore 1.6.1 and 1.6.2, the cores of Infineon's AURIX TC2x and TC3x,
> they are built with the community's GCC 13.4.1 and newlib 4.2.0, built
> from their sources, and run on Ubuntu's QEMU, their output, exit status
> and files carried through its GDB stub (job `tricore`, VERIFY-308 to
> VERIFY-310); `tools/tricore/pins.txt` names the one that does not
> pass.
>
> **GCC 13.2 at `-O2`, `-O3` and `-Os`**
> On Cortex-M, on Cortex-R5F and Cortex-R52 (VERIFY-113), and on
> bare-metal RISC-V, 32-bit and 64-bit (VERIFY-211), GCC 13.2 (Ubuntu
> 24.04's `arm-none-eabi-gcc`, 13.2.rel1, and `riscv64-unknown-elf-gcc`,
> 13.2.0) compiles one check of
> `option_test` wrong at `-O2` and `-Os`, and on Arm at `-O3` too since the
> test has more around it: `option_Point_combine_with` of `Some({3,4})` and `Some({3,4})`,
> with a function that adds two points, gives `Some({3,4})` where it is
> `Some({6,8})`. In a short program of that call GCC folds it to the
> wrong constant. With `-fno-ipa-sra` the test passes, and GCC 15.3
> (the Arm GNU Toolchain 15.3.Rel2) compiles it right; the versions
> between are not measured. With GCC 13.2 for these targets, build with
> `-fno-ipa-sra`, or use a newer GCC.
>
> **GCC on Renesas RX: `double` and the FPU**
> GCC's `double` for RX has 32 bits unless `-m64bit-doubles` is given,
> and `types.h` refuses a 32-bit `double`. Where GCC uses the RX FPU,
> its default for the RX600, it compiles with `-ffinite-math-only`, and
> `-fno-finite-math-only` does not undo it (GCC 13.3, job `renesas`,
> VERIFY-102): every NaN and infinity is assumed away, in Canon-C's code
> as in yours. `algo_cmp_f32` and `algo_cmp_f64` then order a NaN as a
> number, and `random_f32_range` and `random_f64_range`, given an
> infinite bound, do not return at `-O2`; so `compare.h` and `random.h`
> refuse finite math with an `#error` unless `CANON_ALLOW_FINITE_MATH` is
> defined (VERIFY-110), as it is for the job's `rx`, which tests GCC's
> default. Where a NaN or an infinity can occur, build with `-nofpu`,
> with which those checks pass; `double` is
> computed in software either way, since the FPU has single precision
> only. But GCC 13.3's driver links the libraries built for the FPU
> whatever the flags, `-nofpu` and `-mcpu=rx200` among them: libgcc and
> newlib compiled with finite math and the FPU's instructions, whose
> `printf` formats an infinity or a NaN wrongly, and with `%f` writes
> past its buffer. Link the `no-fpu-libs` multilib instead, as the job's
> `rx-nofpu` and `rx-be` do since VERIFY-111
> (`tools/renesas/README.md`). Canon-C formats neither. And at `-O3` and
> `-O2`, at all three RX variants, `saturating_test`'s checks of the
> 64-bit unsigned functions fail (VERIFY-311's run), where `-O0` and
> `-Os` pass: GCC 13.3 miscompiles the test's 128-bit reference, using
> one `b != 0` both to branch and where `b == 0` is meant, so that a
> difference below 0 is not clamped (VERIFY-313). The library's functions
> are right; `tools/renesas/pins.txt` pins the test and names the bug.
>
> **GCC on AVR: a NaN's `!=`**
> With `-mdouble=64`, GCC computes AVR's `double` in its own library,
> libf7. GCC 14.3's (Ubuntu 26.04's avr-gcc) answers `!=` false when an
> operand is a NaN, where C's `!=` is true (job `avr`, VERIFY-213):
> `x != x` does not find a NaN at run time, and `algo_cmp_f64` and
> `algo_cmp_f64_desc` compare a NaN equal to every number, unless GCC
> decides the comparison at compile time. Its `==`, `<`, `<=`, `>`,
> `>=`, `isnan` and `isunordered` are right there, and so is `float`'s
> `!=`.
>
> **`CANON_LIFETIME_DEBUG` without 64-bit atomics**
> The debug mode's token counter is a 64-bit atomic (`lifetime.h`'s
> ladder). Where the target has no lock-free one (a Cortex-M has
> none, nor has 32-bit PowerPC), GCC compiles it to a call of
> `__atomic_fetch_add_8`. On Linux, GCC's libatomic provides it,
> race-free by a mutex: link with `-latomic`. The test build does so
> where its check finds the call needs it (`CMakeLists.txt`,
> VERIFY-095), as the `big-endian-32` job shows on 32-bit PowerPC;
> on 32-bit Arm Linux, whose Armv7-A has a lock-free one (LDREXD and
> STREXD), the `armhf` job shows no test linked with it (VERIFY-112),
> and the `armeb` job none with big-endian data (VERIFY-121). At
> Armv5TEJ and Armv6 GCC calls it, and the `armel` job shows
> `lifetime_test` linked with libatomic, and at `CANON_LIFETIME=debug`
> 24 of the 63 tests (VERIFY-304).
> On bare metal neither libgcc nor newlib or picolibc provides it, and
> the link fails. Define
> `CANON_LIFETIME_NO_ATOMICS` for a single thread of execution: the
> counter is then a plain increment, not race-free
> (`CANON_LIFETIME_ATOMIC_IDS` is 0). Or provide
> `__atomic_fetch_add_8` yourself, with interrupts masked around it.
> The `cortex-m`, `msp430`, `renesas` and `powerpc` jobs define
> `CANON_LIFETIME_NO_ATOMICS`; GCC's V850 port, `renesas`'s, has no
> atomic at all, its RX port has a 4-byte one only, and at 32-bit
> PowerPC it calls `__atomic_fetch_add_8`, which its libgcc does not have.
> The `aarch64` job defines nothing: both its cores have Armv8.1's
> atomics, and GCC compiles the counter to one instruction (`ldadd`).
>
> **stdio**
> stdio enters Canon-C in three ways. The default contract panic
> handler in `core/primitives/contract.h` uses `fprintf` — replace it
> once at startup with `contract_set_handler()` pointing to your UART
> or fault handler, and stdio is never reached again from the entire
> core layer; with no C library at all, define `CANON_FREESTANDING`
> (**Freestanding**, below). The second is `util/file.h`, which reads and
> writes files. The third is what prints to a `FILE*`, `diag_print()` and
> `log.h`: avoid these on bare-metal. Use `diag_render()` instead: it writes the same output
> into a caller-supplied `char[]` buffer with no `FILE*` dependency,
> and the caller sends that buffer to UART, CAN, flash, or whatever
> the platform provides. Everything else in Canon-C that includes
> `<stdio.h>` does so only for `snprintf` in optional formatting
> functions — skip those call sites and the dependency is inert on
> toolchains with stub stdio support (newlib, picolibc).
> The library's own format strings print a `usize` with `%lu` where
> `size_t` has 32 bits or fewer and with `%llu` where it is wider, not
> with C99's `%zu`, which a printf built without C99's formats (Ubuntu's
> newlib, newlib-nano) prints as written (VERIFY-091). newlib-nano's
> printf has no `%llu` either: on a 64-bit target, link a printf that
> has it.
>
> **malloc / free**
> `core/memory.h` includes `<stdlib.h>` and provides `mem_alloc()` /
> `mem_free()` as explicit wrappers over `malloc` / `free` (not under
> `CANON_FREESTANDING`, which has no heap: **Freestanding**, below).
> `core/arena.h` and `core/pool.h` include `memory.h` but never call
> `malloc` — they operate entirely on caller-supplied buffers. The heap
> dependency is only active if your code calls `mem_alloc()`,
> `mem_alloc_type()`, or `mem_alloc_array()` directly, or a function that
> calls them: vec's heap constructor and destructor,
> `vec_<type>_alloc()` and `vec_<type>_free()`; and `util/str/`'s
> `cstr_alloc_copy()`, `cstr_alloc_concat()`, `cstr_alloc_sub()`,
> `cstr_alloc_join()` and `cstr_free()`. Everything in
> `data/convenience/` (dynvec, smallvec, dynstring) uses heap allocation
> internally. The library calls the heap nowhere else; `region_end()`
> calls the cleanup hooks you registered, which may be `free`. In the 28
> proof units, `15 · MetAcsl` checks this at every call (VERIFY-086).
>
> On bare-metal, if you avoid those functions and `data/convenience/`, no
> `malloc` is ever reached. If you do need heap allocation, `#define
> malloc`, `realloc`, and `free` to your RTOS allocator (e.g. FreeRTOS's
> `pvPortMalloc` / `pvPortReAlloc` / `vPortFree`) before including any
> Canon-C header. This single redefinition propagates through the entire
> dependency chain automatically.
>
> **What requires no mitigation at all**
> `core/primitives/types.h`, `core/primitives/sizes.h`,
> `core/primitives/bits.h`, `core/primitives/checked.h`,
> `core/primitives/saturating.h` and `core/primitives/compare.h` pull in
> only freestanding headers
> (`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`) and are safe on any
> 32-bit-or-wider target without modification; for 16-bit-`size_t`
> targets see **Platform tiers** below. `core/scope.h` is the most
> portable header in Canon-C — it has zero header dependencies at all,
> not even freestanding ones, and is safe on any target including
> bare-metal and freestanding environments with no libc. All other
> `core/` headers include `contract.h` — they require the handler
> replacement described above. (`checked.h` in a debug build uses
> `<assert.h>`, unless `contract.h` was included before it, or
> `CANON_FREESTANDING` is defined: then the contract handler.)
>
> **Freestanding: no C library** (VERIFY-177, VERIFY-178)
> A program with no C library at all, a kernel or a boot loader, defines
> `CANON_FREESTANDING` before it includes any Canon-C header. It has
> C99's freestanding headers, and from its environment `memcpy`,
> `memmove`, `memset` and `memcmp`, which GCC requires of a freestanding
> environment in any case, and `strlen`, which C23 requires of a
> freestanding implementation; `core/primitives/memops.h` declares those
> five. `contract.h` then includes neither `<stdio.h>` nor `<stdlib.h>`,
> and has no default handler: the program installs its own with
> `contract_set_handler()`. Until it does, and after a handler that
> returns, a failed contract stops at `__builtin_trap()`, which GCC and
> Clang compile to the target's trap instruction, or, on a target that
> has none, to a call of `abort()`, which the program must then provide;
> under `CANON_NO_GNU_EXTENSIONS`, and with another compiler, in an
> endless loop. Under Frama-C nothing changes.
>
> Nor has such a build a heap. `core/memory.h` includes no `<stdlib.h>`
> and has no `mem_alloc()`, `mem_free()`, `mem_alloc_array_checked()`,
> `mem_alloc_type()` or `mem_alloc_array()`; the vec no
> `vec_<type>_alloc()` or `vec_<type>_free()`; and `util/str/` no
> `cstr_alloc_copy()`, `cstr_alloc_concat()`, `cstr_alloc_sub()`,
> `cstr_alloc_join()` or `cstr_free()`. None is declared, so a call of one
> does not compile, or, with a compiler that only warns of an undeclared
> function, does not link. Memory comes from the program: arenas, pools
> and regions on its buffers, and vecs on a buffer of its own
> (`vec_<type>_init()`) or an arena's (`vec_<type>_arena_alloc()`), as
> MISRA C:2012's Directive 4.12, no dynamic memory allocation, would have
> it.
>
> Nor does it format numbers: `data/stringbuf.h` has neither
> `stringbuf_append_fmt()` nor `stringbuf_append_fmt_va()`, which are
> `vsnprintf`'s. The rest of it is there, so a text can be built from strings,
> views and characters (VERIFY-395).
>
> The job `freestanding` (`2 · Platforms`) compiles every public header
> with `-ffreestanding`, `CANON_FREESTANDING` and the compiler's own
> headers alone, with GCC and Clang, at x86-64 and i386, and holds what
> it finds (`tools/freestanding/pins.txt`). 77 of the 88 compile: all of
> `core/` and `algo/`; `semantics/` but `diag.h`; `data/` but the five
> below; and in `util/`, `crc.h`, `random.h` and `util/str/`'s five. They
> call nothing but those five functions and the compiler's helpers: at
> i386, `checked_div_u64` and `checked_mod_u64` call `__udivdi3` and
> `__umoddi3`, `checked_div_i64` and `checked_mod_i64` `__divdi3` and
> `__moddi3`, and `saturating_mul_u64` and `saturating_mul_i64`
> `__udivdi3` and `__divdi3`; with GCC, `bits_popcount` calls
> `__popcountdi2` where the target has no popcount instruction (x86-64's
> baseline, i386), and at i386 `bits_ctz` calls `__ctzdi2`. Link libgcc,
> as GCC asks of a freestanding program, or, for `bits.h`, define
> `CANON_BITS_FORCE_FALLBACK`. The other 11 need a C library: each is
> refused at the C library header it includes, or at an `#error` that says
> what it lacks, and its code calls, of the C library, as the job finds it:
>
> | headers | refused at | calls |
> |---------|------------|-------|
> | `data/convenience/dynvec.h` | `<stdlib.h>` | `malloc`, `realloc`, `free` |
> | `data/convenience/smallvec.h` | `<stdlib.h>` | `malloc`, `free` |
> | `data/convenience/dynstring.h` | `<stdlib.h>` | `malloc`, `realloc`, `free`, `vsnprintf` |
> | `data/vec/vec_fmt.h`, `data/hashmap/hashmap_fmt.h` | an `#error` | `vsnprintf`, in `stringbuf_append_fmt()` |
> | `semantics/diag.h` | `<stdio.h>` | `fprintf`, `snprintf` |
> | `util/log/log.h`, `util/log/log_macros.h` | `<stdio.h>` | `vfprintf`, `fputs`, `fputc`, `fflush`, `stdout`, `stderr` |
> | `util/file.h` | `<stdio.h>` | `fopen`, `fclose`, `fread`, `fwrite`, `ferror`, `remove`, `rename`, `errno` |
> | `util/parse.h` | `<errno.h>` | `strtod`, `strtoll`, `strtoull`, `errno` |
> | `util/stopwatch.h` | `<time.h>` | `clock_gettime` |
>
> **Platform tiers**
>
> Canon-C's platform requirements are layered and compile-time enforced —
> each header guards the requirement it introduces, at its origin, once,
> so an unsupported target fails loudly at the first header that needs
> the missing capability, never silently.
>
> **Tier 0** — 8-bit bytes and the C99 exact-width integer types,
> enforced in `types.h` and inherited by every header through inclusion.
> The Tier 0 subset — `types.h`, `bits.h`, `compare.h`, `scope.h`,
> `contract.h`, since VERIFY-141 `checked.h`, and since VERIFY-311
> `saturating.h` — works on any
> conforming target, including 16-bit-`size_t` MCUs. `types.h` also
> requires a 64-bit `double`
> (`f64`); a 32-bit `double` does not conform anyway, since C requires
> `DBL_DIG` of at least 10. AVR's GCC has a 32-bit `double` by default,
> so on AVR Tier 0 needs `-mdouble=64` (GCC 10 and later); an older or
> default avr-gcc is refused at `types.h`. CI checks
> both halves on AVR with avr-gcc 7 (job `embedded`, VERIFY-048): the
> refusal, and, with that one check removed in a scratch copy, that
> Tier 0 compiles and Tier 1 is refused by its `#error`. The job `dspic`
> (VERIFY-107) checks the same for dsPIC and PIC24's core, with
> Microchip's XC-DSC, whose `double` has 32 bits unless
> `-fno-short-double`: measured at its run 1 and enforced since VERIFY-108,
> the tiers fall there as on AVR. On MSP430X,
> whose `int` has 16 bits, the job `msp430` (VERIFY-096) builds each
> test with TI's GCC, whose `double` has 64 bits, at the small memory
> model (a 16-bit `size_t`) and the large (a 20-bit one), and runs those
> that build under the GDB simulator: Tier 1 refuses both `size_t`s, so
> the tests that build are those below it. Those of `types.h`, `bits.h`,
> `compare.h`, `contract.h`, `scope.h`, `slice.h`, `ownership.h`,
> `option.h`, `result.h`, `error.h`, `fold.h`, `parse.h`, `lifetime.h`,
> `random.h`, `diag.h` and `log.h`, and the AUTOSAR integration's, pass
> there: every test that builds (VERIFY-098). Since VERIFY-141 so does
> that of the hashmap declared and defined apart (`hashmap_decl.h`,
> `hashmap_defn.h`), and `checked.h`'s at the small model, but at its
> `-O0`, where its code does not fit the model's 64 KB. At the large model
> TI's assembler rejects `checked.h`'s test: GCC compares a 20-bit value
> with `PTRDIFF_MIN`, -0x80000, as `CMPA`'s immediate, which binutils'
> MSP430 assembler refuses until 2.45 (VERIFY-142). `saturating_test`
> passes at both models and every build type since VERIFY-314, whose
> header multiplies in the type twice as wide where `usize` has 32 bits
> or fewer. Until then the large model's assembler rejected it past
> `-O0`, and at `-O0` it failed: TI's GCC 9.3.1 folds
> `saturating_mul_usize`'s `b <= CANON_USIZE_MAX / a` into an overflow
> check whose code never sets its flag, so that no product saturated
> (VERIFY-313). `crc.h`'s test (VERIFY-317) is built at both models and
> every build type, and no pin names it. Each
> test that does not build or pass is pinned with the reason
> (`tools/msp430/pins.txt`, VERIFY-097).
> On AVR, the job `avr` (VERIFY-213) builds each test with Ubuntu 26.04's
> avr-gcc 14 at `-mdouble=64` for an ATmega1284P, and runs those that
> build under simavr: the tests of `types.h`, `bits.h`, `compare.h`,
> `contract.h`, `slice.h`, `ownership.h`, `option.h`, `result.h`,
> `error.h`, `fold.h`, `lifetime.h` and `random.h`, of the hashmap
> declared and defined apart and of the AUTOSAR integration, and
> `checked.h`'s but at `-O0`, where its strings do not fit the
> ATmega1284P's 16 KB of RAM, which holds a program's constants on AVR,
> and `saturating.h`'s since VERIFY-311 and `crc.h`'s since VERIFY-317,
> at every build type.
> They pass but `random_test`, and `compare_test` at `-O0`, for GCC's
> `!=` of a NaN (the bare-metal section). avr-libc has no files and no
> `strtoll`, so the tests of `scope.h`, `diag.h`, `log.h` and `parse.h`
> are not built there.
> Tier 0 means "freestanding plus
> stub-capable libc headers": `contract.h` pulls in `<stdio.h>` and
> `<stdlib.h>` for its default panic handler — swap the handler as
> described above and stdio is never reached; with `CANON_FREESTANDING`
> it pulls in neither (**Freestanding**, above).
>
> **Tier 1** — `size_t` >= 32 bits, enforced in `sizes.h` beside the
> size literals that need it. Covers `sizes.h`, `ptr.h`, and everything
> built on them: arenas, pools, and every collection but the hashmap's
> core (`hashmap.h`, `hashmap_decl.h`, `hashmap_defn.h`). (`slice.h`,
> `borrow.h` and that core include only Tier 0 headers; `slice.h`'s test
> passes at MSP430X's 16- and 20-bit `size_t`s, VERIFY-096.) On
> a 16-bit-`size_t` target the size literals (`CANON_GB`) would wrap to
> 0 under well-defined unsigned arithmetic and silently zero every
> capacity constant; the guard turns that silent breakage into a named
> compile-time refusal. (`checked.h`, whose `CANON_*SIZE_*` limits are
> `types.h`'s, sat at Tier 1 until VERIFY-141, for its include of
> `sizes.h` alone. Its arithmetic is width-correct; GCC's
> `__builtin_mul_overflow` is not at a 20-bit `size_t`, MSP430X's large
> model's, where it reports no overflow. `checked_mul` takes its fallback
> wherever `size_t` has neither 16, 32 nor 64 bits, and
> `checked_mul_isize` wherever `ptrdiff_t` has not.)
>
> **Tier 2** — hosted libc: a working `malloc`, retargeted stdio, OS
> clocks. Covers `memory.h`, `data/convenience/`, file I/O, logging,
> parsing, and timing, with the mitigations described above. Hosted-ness
> is a runtime/link property the preprocessor cannot test
> (`__STDC_HOSTED__` tracks a compilation mode, not whether `malloc`
> works), so Tier 2 is enforced by documentation at origin and by the
> linker, not by guards.
>
> Full 16-bit support for the Tier 1 layers is deliberately deferred —
> it would require width-conditional constants, a 16-bit verification
> run, and per-width coverage re-derivation. It will be revisited if and
> when a concrete user with a concrete 16-bit target materializes. The
> same holds below Tier 0, for targets with no 8-bit bytes or no 64-bit
> `double`, where none of Canon-C compiles today:
> [issue #14](https://github.com/eclipse-canon-c/Canon-C/issues/14)
> records what a subset tier for each would take
> (`docs/architectures.md`, "Not supported").

---

## Where CI checks it

Every push to master runs the checks its changes can affect. A
configuration not listed in these documents is not checked.

- **Builds and tests**: the full suite with GCC, Clang and MSVC on Linux,
  Windows and macOS, MSVC also on Windows on Arm64 (VERIFY-265), and
  with TinyCC on Linux, a C99 compiler without
  `__GNUC__` (VERIFY-263); Debug with AddressSanitizer and
  UndefinedBehaviorSanitizer, Valgrind and libFuzzer; C99, and C11, C17 and
  C23; and the tests compiled as C++17, C++20 and C++23 (VERIFY-335).
- **Architectures**: which are tested on, compiled for, or proved at, each
  with the job that shows it, and which are not supported and why:
  [`docs/architectures.md`](docs/architectures.md).
- **Formal verification**: Frama-C/WP on every verified unit, the ten core/
  units at ten machine models, and with memory safety that the hash map finds
  what was stored in it (VERIFY-414) and that no element of a priority queue
  comes before its front, by any comparator that is an order (VERIFY-427);
  each of compare.h's 24 comparators proved a
  total order, of its code (VERIFY-084); Coq for the twelve goals of bits.h
  the provers leave; CBMC on core/primitives/'s functions, bits.h's
  eighteen, checked.h's thirty-five, saturating.h's thirty but its four 64-bit
  products, which no solver tried decides in minutes (VERIFY-311),
  compare.h's twenty-four, ptr.h's
  twenty-one, contract.h's three and lifetime.h's ids, each against what
  it computes, for every input, core/memory.h's twenty-seven on ranges of
  up to 16 bytes, core/arena.h's twenty-three for any arena,
  core/pool.h's twenty-one for any pool of up to 32 slots of up to 512
  bytes, core/region.h's twelve for any Region, core/slice.h's
  forty-one on views of up to 16 bytes, core/ownership.h's eight for
  wrappers of NULL or of a pointer into an object (VERIFY-214 to
  VERIFY-222, VERIFY-227, VERIFY-228), data/vec/vec.h's six whose goals
  WP leaves unproved, on vectors of up to 8 elements, an allocation's of
  any capacity (VERIFY-259), Option's six and Result's five combinators
  whose goals WP leaves unproved, each a call through a callback
  (VERIFY-260), data/bitset.h's twelve whose goals WP leaves unproved,
  on bitsets of up to 192 bits (VERIFY-261), and the nine left in data/
  and semantics/ whose goals WP leaves unproved, the hashmap's mask,
  array.h's three, borrow.h's two equalities, vec_fmt.h's callback
  formatter and the priority queue's pq_cmp_ (VERIFY-262), and vec.h's
  as_bytes and six of the priority queue's typed functions, on queues of
  up to 4 elements (VERIFY-369), algo/'s functions, on
  arrays of up to 5 elements (VERIFY-370, VERIFY-374), and those of
  dynvec, smallvec and dynstring, which grow in the heap, each
  allocation succeeding or not (VERIFY-387), and util/'s, on short
  texts, messages and files (VERIFY-389), and data/hashmap/'s sixteen,
  on any sound map of up to 4 slots (VERIFY-412), and the priority queue's
  order on up to 7 elements (VERIFY-416); CPAchecker, a
  second model checker, on CBMC's harnesses of core/, by other methods:
  of the 442 runs CBMC verifies there, 285 held true again, and 372 free
  of signed overflow under its own analysis for it; the others left out,
  where CPAchecker stops at GCC's atomics or does not decide, or whose
  claims use CBMC's own primitives, or set aside, its false reports: each
  with why, beside CBMC's, unit by unit and path by path, in
  docs/verification.md (VERIFY-229 to VERIFY-247, VERIFY-253); the three
  provers' agreement; Eva on a program for each unit at the ten machine
  models, every result pinned:
  [`docs/verification.md`](docs/verification.md).
- **Which workflow holds which job**, and where a new one goes:
  [`.github/workflows/README.md`](.github/workflows/README.md).

---

## Examples

Canon-C is not about writing less code. It is about writing code that stays
readable, explicit, and safe as the codebase grows. The `...` below represents
real programs — the conventions you see in each snippet are the same ones
you will find everywhere in a Canon-C codebase, whether it is 300 lines or
30,000. The snippets assume their Option and Result types are defined once,
in a header of your own, as in **Usage** below: `CANON_RESULT(int, Error)`
gives `result_int_Error`. Each "WITH Canon-C" snippet is compiled as shown,
with the includes it shows, by `17 · README examples`, which also builds
and runs Usage (VERIFY-109), and every example in the headers' comments
(VERIFY-387).

---

### Contracts — preconditions are visible at every function boundary
```c
/* WITHOUT Canon-C — preconditions are invisible or scattered */
int process(Arena* arena, Config* cfg, size_t count) {
    if (!arena) return -1;  /* what does -1 mean? */
    if (!cfg)   return -1;  /* same code, different cause — indistinguishable */
    if (!count) return -1;  /* caller has no idea which check failed */
    /* ... */
}
```
```c
/* WITH Canon-C — preconditions are visible, grep-able, self-documenting */
#define CANON_CONTRACT_IMPL
#include "core/arena.h"
#include "core/ownership.h"
#include "core/primitives/contract.h"

result_int_Error process(
    borrowed(Arena*)  arena,
    borrowed(Config*) cfg,
    usize             count)
{
    require_msg(arena != NULL, "process: arena is NULL");
    require_msg(cfg   != NULL, "process: cfg is NULL");
    require_msg(count  > 0,    "process: count must be > 0");

    /* ... */
}
```

No silent failures. No NULL dereferences discovered at 3am.
Every precondition is visible, grep-able, and self-documenting.

---

### Ownership — intent is visible at every call site
```c
/* WITHOUT Canon-C — ownership is implicit, conventions drift */
Config* config_create(uint8_t* buffer, size_t size); /* owned? borrowed? */
char*   config_get_name(const Config* cfg);           /* heap copy? pointer into cfg? */
void    config_destroy(Config* cfg);                  /* can I use cfg after this? */

/* ... 2000 lines later ... */

Config* cfg  = config_create(buf, sizeof(buf));
char*   name = config_get_name(cfg);
config_destroy(cfg);
printf("%s\n", name); /* is name still valid? nobody knows */
```
```c
/* WITH Canon-C — intent is visible at every call site */
#include "core/ownership.h"
#include "core/slice.h"

/* caller receives ownership — caller must free */
owned(Config*)  config_create(owned(u8*) buffer, usize size);

/* callee borrows — caller retains ownership */
str_t           config_get_name(borrowed(const Config*) cfg);

/* callee consumes — caller must not use after */
void            config_destroy(dropped(Config*) cfg);

/* ... 2000 lines later, still the same conventions ... */

owned(Config*) cfg  = config_create(buf, sizeof(buf));
str_t          name = config_get_name(cfg);
config_destroy(cfg); /* cfg is now invalid — dropped() makes this obvious */
```

No convention drift. A new contributor reading any function signature
immediately knows who owns what.

---

### Cleanup — pairing acquisition with release
```c
/* WITHOUT Canon-C — allocations are scattered, lifetimes implicit */
void process(void) {
    void* a = malloc(256);
    void* b = malloc(512);
    if (!validate(a)) {
        free(a);
        return; /* b leaked */
    }
    free(a);
    free(b);
    /* ... 500 lines of this ... */
}
```
```c
/* WITH Canon-C — cleanup is paired with acquisition, visible at the site */
#include "core/arena.h"
#include "core/scope.h"

u8    backing[4096];
Arena arena;
arena_init(&arena, backing, sizeof(backing));

ArenaMark mark = arena_mark(&arena);
DEFER(arena_reset_to(&arena, mark)) {
    /* allocations made in this block live until the block ends */
    void* tmp = arena_alloc(&arena, 256);

    /* ... work that runs to completion ... */
}
/* arena reset to `mark` here — no manual free */

/* ... 500 lines later, same arena, still predictable ... */
```

No hidden allocations. No malloc scattered across the codebase.
Lifetime boundaries are visible at the site where they are declared.

`DEFER` (from `core/scope.h`) handles run-to-completion blocks like
this cleanly — the body runs straight through, the cleanup expression
fires at the closing brace. But most real functions have error-return
paths *after* a resource has been acquired, and `DEFER` does not fire
on `return`, `break`, or outward `goto`. For those functions, the
standard C99 `goto cleanup;` idiom is what Canon-C recommends — not
as a library feature, but because it is already the right tool for
that shape of function. Here is what it looks like paired with
`require_msg` for the precondition check:

```c
/* WITHOUT Canon-C — cleanup scattered across every exit path */
int load_calibration(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    void* buf = malloc(4096);
    if (!buf) {
        fclose(f);              /* must remember f */
        return -1;
    }

    if (fread(buf, 1, 4096, f) != 4096) {
        free(buf);              /* must remember buf */
        fclose(f);              /* must remember f */
        return -1;
    }

    if (!verify_crc(buf)) {
        free(buf);              /* must remember buf */
        fclose(f);              /* must remember f */
        return -1;
    }

    apply(buf);

    free(buf);
    fclose(f);
    return 0;
}
```
```c
/* WITH Canon-C — one cleanup block, every exit routed through it */
#define CANON_CONTRACT_IMPL
#include "core/ownership.h"
#include "core/primitives/contract.h"
#include "my_types.h"   /* CANON_RESULT(usize, Error), as in Usage */

#define CALIBRATION_BYTES 4096u

result_usize_Error load_calibration(borrowed(const char*) path) {
    require_msg(path != NULL, "load_calibration: path is NULL");

    result_usize_Error r;
    FILE* f   = NULL;
    void* buf = NULL;
    usize n;

    f = fopen(path, "rb");
    if (!f) { r = result_usize_Error_err(ERR_IO_FAILED); goto done; }

    buf = malloc(CALIBRATION_BYTES);
    if (!buf) { r = result_usize_Error_err(ERR_OUT_OF_MEMORY); goto done; }

    n = fread(buf, 1, CALIBRATION_BYTES, f);
    if (n != CALIBRATION_BYTES) { r = result_usize_Error_err(ERR_IO_FAILED);      goto done; }
    if (!verify_crc(buf))       { r = result_usize_Error_err(ERR_INVALID_FORMAT); goto done; }

    apply(buf);
    r = result_usize_Error_ok(n);

done:
    if (buf) free(buf);
    if (f)   fclose(f);
    return r;
}
```

One cleanup block, listed in reverse acquisition order, reached by
every exit path through a single `goto done`. Adding a new error path
later means adding one line — the `goto done` automatically routes
through the existing cleanup. Nothing to remember, nothing to forget.
The Result is set where each outcome is known, each failure with its
own `Error` from `semantics/error.h`; `done:` only tears down, and
returns what was set.

**`DEFER` and `goto cleanup;` are complementary, not alternatives.**
`DEFER` is Canon-C's contribution, supplied by `core/scope.h` — a
C99-portable macro that pairs cleanup with acquisition for
run-to-completion blocks where the body runs straight through without
error-return paths. `goto cleanup;` is plain C99 and needs no header,
no macro, no library support. Canon-C recommends it for error-handled
functions because it is already the right tool for that shape, proven
at scale in the Linux kernel, glibc, and every major C codebase that
handles errors carefully. Canon-C did not invent it and does not
reinvent it. A single function may use both — `goto cleanup;` for the
outer error-handled structure, `DEFER` for a straight-line inner block
such as a scratch arena checkpoint.

**Contracts versus error propagation — two tools, two categories of
failure.** Notice that the example above uses `require_msg(path != NULL, ...)`
at the top *and* `if (!f) { r = result_usize_Error_err(ERR_IO_FAILED); goto done; }`
further down.
These are not redundant — they check different categories of failure.
`require_msg` (from `core/primitives/contract.h`) is for **programmer
errors**: NULL pointers where NULL is forbidden, preconditions the
caller promised to honor, invariants that must hold if the code is
correct. If a contract fires, the program has a bug and `require_msg`
panics to stop before damage spreads. Runtime failures are different:
`fopen` returning NULL, allocation failing, a hardware register not
responding, a checksum not matching. These are **not bugs** — they are
real conditions a correct program must handle. For those, propagate
the failure to the caller as a value — most Canon-C functions do this
with `Result<T, Error>` in the return type (as this example does, and the
next one carries across calls), pairing it with `goto cleanup;` inside the function body when resources
need to be released before the Result leaves. `Result` is how the
failure *leaves* the function; `goto cleanup;` is how the function
*tears down* its state before the Result leaves. The two roles are
orthogonal — one is about call signatures, the other is about internal
control flow — and a well-written function with both error paths and
resources to release will usually use both together.

Using `require_msg` for a recoverable runtime failure converts an
error into a crash; using `Result` for a contract violation hides a
bug behind an error value. The rule for picking between contracts and
error propagation is simple: **if the failure means your code has a
bug, use a contract. If the failure means reality didn't cooperate,
propagate the error through `Result`.**

---

### Error propagation — failures are values, not surprises
```c
/* WITHOUT Canon-C — errors are easy to ignore, origin is lost */
int parse_and_validate(Arena* arena, const char** inputs, size_t count) {
    int vec[MAX];
    if (collect(arena, inputs, count, vec) < 0) return -1; /* which error? */
    if (validate(vec)                      < 0) return -1; /* same -1, different cause */
    return sum(vec);
}

/* ... caller, 1000 lines away ... */

int result = parse_and_validate(&arena, inputs, count);
if (result < 0) {
    printf("something failed\n"); /* no idea what or where */
}
```
```c
/* WITH Canon-C — failures are values, propagation is explicit */
#include "core/arena.h"
#include "core/ownership.h"
#include "semantics/result/result.h"
#include "semantics/error.h"

result_int_Error parse_and_validate(
    borrowed(Arena*)       arena,
    borrowed(const char**) inputs,
    usize                  count)
{
    require_msg(arena  != NULL, "arena is NULL");
    require_msg(inputs != NULL, "inputs is NULL");

    vec_int vec;
    TRY(int, Error, collect(arena, inputs, count, &vec));

    /* ... */

    TRY(int, Error, validate(&vec));

    return result_int_Error_ok(sum(&vec));
}

/* ... caller, 1000 lines away ... */

result_int_Error r = parse_and_validate(&arena, inputs, count);
Error e;
if (result_int_Error_get_err(r, &e)) {
    fprintf(stderr, "Failed: %s\n", error_message(e));
}
```

No errno. No sentinel returns. No forgotten error checks.
Failures propagate explicitly through the entire call chain.

---

### Error context — the full chain, no allocation, no framework
```c
/* WITHOUT Canon-C — one error code reaches the surface, context is gone */
int load_config(const char* path, int* out_timeout) {
    const char* raw = read_field(path, "timeout");
    if (parse_int(raw, out_timeout) < 0)
        return -1; /* caller sees -1. was it a missing file? bad field? overflow? */
    return 0;
}

/* ... surface ... */

if (load_config("config.txt", &timeout) < 0) {
    printf("config failed\n"); /* the chain is gone — root cause is invisible */
}
```
```c
/* WITH Canon-C — full chain survives from root cause to surface */
#include "core/ownership.h"
#include "semantics/diag.h"
#include "semantics/result/result.h"
#include "semantics/error.h"
#include "util/parse.h"

/* ... deep in the call chain ... */

static bool parse_timeout(
    borrowed(const char*) str,
    int*                  out,
    Diag*                 diag)
{
    require_msg(str != NULL, "parse_timeout: str is NULL");
    require_msg(out != NULL, "parse_timeout: out is NULL");

    result_i64_Error r = parse_i64(str, NULL);
    if (!result_i64_Error_is_ok(r)) {
        DIAG_PUSH(diag, ERR_PARSE_FAILED, "timeout value is not a valid integer");
        return false;
    }

    i64 seconds = result_i64_Error_unwrap(r);
    if (seconds < 0 || seconds > 86400) {
        DIAG_PUSH(diag, ERR_OUT_OF_RANGE, "timeout is not between 0 and 86400 seconds");
        return false;
    }

    *out = (int)seconds;       /* it fits: checked above */
    return true;
}

/* ... one level up ... */

static bool load_config(
    borrowed(const char*) path,
    int*                  out_timeout,
    Diag*                 diag)
{
    require_msg(path        != NULL, "load_config: path is NULL");
    require_msg(out_timeout != NULL, "load_config: out_timeout is NULL");

    const char* raw_value = /* ... read from file ... */ "bad_value";

    DIAG_PROPAGATE(
        parse_timeout(raw_value, out_timeout, diag),
        diag,
        ERR_INVALID_FORMAT,
        "failed to parse timeout field in config",
        false
    );

    return true;
}

/* ... surface, 1000 lines away ... */

Diag diag = diag_init();
int  timeout;

if (!load_config("config.txt", &timeout, &diag)) {
    diag_print(&diag, stderr);
}

/*
 * Output:
 * [0] parse.c:24 in parse_timeout() — error 3: "timeout value is not a valid integer"
 * [1] config.c:51 in load_config()  — error 4: "failed to parse timeout field in config"
 *
 * No heap allocation. No logging framework. No lost context.
 * The full chain survives from root cause to surface — stack allocated.
 */
```

Without `diag.h`, the caller sees one error code and nothing else.
With `diag.h`, the full context chain propagates from root cause to
surface — allocation-free, framework-free, visible at every level. A chain
longer than its `DIAG_MAX_FRAMES` (8) keeps the root cause and the newest
frames.

---

### Borrow lifetime — know when a borrowed value is still valid
```c
/* WITHOUT Canon-C — stale borrows are silent undefined behavior */
const char* get_name(Arena* scratch) {
    char* name = arena_alloc(scratch, 64);
    strcpy(name, "Alice");
    arena_reset(scratch); /* name is now dangling — nothing warns you */
    return name;
}

/* ... 500 lines later ... */

const char* name = get_name(&scratch);
/* scratch was reset somewhere in between */
printf("%s\n", name); /* undefined behavior — crash or silent corruption */
```
```c
/* WITH Canon-C — borrow validity is assertable at any point */
#include "core/region.h"
#include "core/arena.h"
#include "semantics/borrow.h"

u8    backing[2048];
Arena scratch;
arena_init(&scratch, backing, sizeof(backing));

Region r;
region_begin(&r);
region_attach_arena(&r, &scratch); /* arena resets automatically on region_end */

/* stamp the borrow with this region's lifetime */
region_id_t  rid  = region_id(&r);
borrowed_str name = borrowed_str_from_cstr("Alice", &r);

/* ... pass name through several layers of the codebase ... */

/* assert the region is still alive before using name */
region_assert_borrow_valid(&r, rid);

/* ... work with name ... */

region_end(&r);
/* arena reset, cleanup hooks fired in reverse registration order */
/* name is now invalid — region is closed                         */

/* ... 500 lines later ... */

/* if someone tries to use name here: */
region_assert_borrow_valid(&r, rid); /* fires — region is closed */

/*
 * Plain C: stale borrows are silent — undefined behavior, data corruption,
 *          crashes that only appear in production under specific conditions.
 *
 * Canon-C: borrow validity is assertable at any point in the codebase.
 *          The region carries the lifetime. The assertion catches misuse early.
 */
```

Three enforcement levels — no code changes needed between them:

- **Default** — assertions are debug-only, compiled away with `NDEBUG`
- **`CANON_STRICT`** — assertions are always-on in every build including production
- **Frama-C + `CANON_NO_REQUIRE`** — borrows proved statically, zero runtime cost

The `...` represents real programs where borrowed values travel far
from their source — exactly where stale borrows become invisible bugs.

The assertion fires while the region is closed. Once the same region is
open again, it tells an old borrow from a new one only in a build with
`CANON_LIFETIME=debug`, where each opening has an ID of its own; without
it, a region's ID is its address. So let no borrow, and no saved
`region_id()`, outlive `region_end` (`core/region.h`, "ID design").

---

## Usage

Canon-C is **header-only**: there is no library to build or link. To use it:

1. **Put the repository's root on your include path**, and include each
   header by its path from there. Canon-C's headers include one another the
   same way (`core/arena.h` includes `"core/primitives/types.h"`), so the
   root itself must be on the path, not the folder that holds it.
2. **Define `CANON_CONTRACT_IMPL` in exactly one `.c` file**, before it
   includes Canon-C. That file holds the definition of the contract
   handler, which the others refer to; with none, or more than one, the
   program does not link (`core/primitives/contract.h`).
3. **Compile as C99 or later**, or as C++17 or later ("From C++", below).

`option.h` and `result.h` define no types by themselves: `CANON_OPTION(T)`
and `CANON_RESULT(T, E)` create them, once per type, at file scope. Put
those lines in a header of your own, not in a `.c` file: Clang's
`-Wunused-function` reports each generated function a `.c` file does not
call, and does not for functions that come from a header.

```c
/* my_types.h: the Option and Result types this program uses */
#ifndef MY_TYPES_H
#define MY_TYPES_H
#include "semantics/error.h"
#include "semantics/option/option.h"
#include "semantics/result/result.h"

CANON_OPTION(int)          /* option_int: an int, or none */
CANON_RESULT(int, Error)   /* result_int_Error: an int, or an Error */

#endif
```

```c
/* main.c */
#define CANON_CONTRACT_IMPL
#include <stdio.h>
#include <stdlib.h>
#include "core/arena.h"
#include "core/ownership.h"
#include "my_types.h"

/* The first even value, or none: absence is a value, not -1. */
static option_int first_even(borrowed(const int*) xs, usize n)
{
    require_msg(xs != NULL, "first_even: xs is NULL");
    for (usize i = 0; i < n; i++) {
        if (xs[i] % 2 == 0) {
            return option_int_some(xs[i]);
        }
    }
    return option_int_none();
}

/* Each failure has its own Error, not a shared 1. */
static result_int_Error run(borrowed(Arena*) arena)
{
    require_msg(arena != NULL, "run: arena is NULL");

    int *xs = arena_alloc(arena, 3u * sizeof(int));
    if (xs == NULL) {
        return result_int_Error_err(ERR_OUT_OF_MEMORY);
    }
    xs[0] = 3; xs[1] = 8; xs[2] = 5;

    option_int even = first_even(xs, 3u);
    if (option_int_is_none(even)) {
        return result_int_Error_err(ERR_NOT_FOUND);
    }
    return result_int_Error_ok(option_int_unwrap(even));
}

static u64 backing[32];

int main(void)
{
    Arena arena;
    arena_init(&arena, backing, sizeof backing);

    result_int_Error r = run(&arena);
    Error e;
    if (result_int_Error_get_err(r, &e)) {
        fprintf(stderr, "failed: %s\n", error_message(e));
        return EXIT_FAILURE;
    }
    printf("first even: %d\n", result_int_Error_unwrap(r));
    return EXIT_SUCCESS;
}
```

Some headers make a type themselves, for their own functions return it. A
program that includes one does not make that type again; one whose own header
makes it first says so with the type's guard, beside it
(`#define CANON_RESULT_USIZE_ERROR_DEFINED`):

| type | made by | guard |
|------|---------|-------|
| `result__Bool_Error`, by `CANON_RESULT(_Bool, Error)` | `vec`, `smallvec`, `deque`, `stack`, `queue`, `priority_queue`, `hashmap`, `algo/fold/`, `util/log/log.h` | `CANON_RESULT_BOOL_ERROR_DEFINED` |
| `result_usize_Error` | `util/file.h`, `util/str/str_split.h` | `CANON_RESULT_USIZE_ERROR_DEFINED` |
| `result_str_t_Error` | `util/file.h`, `util/str/intern.h` | `CANON_RESULT_STR_T_ERROR_DEFINED` |
| `result_i64_Error`, `result_u64_Error`, `result_f64_Error` | `util/parse.h` | `CANON_RESULT_I64_ERROR_DEFINED`, `…_U64_…`, `…_F64_…` |
| `option_usize` | `algo/find/`, `algo/search/`, `data/bitset.h`, `util/str/str_view.h` | `CANON_OPTION_USIZE_DEFINED` |
| `option_isize` | `data/range.h` | `CANON_OPTION_ISIZE_DEFINED` |
| `option_charp` | `util/str/str.h` | `CANON_OPTION_CHARP_DEFINED` |

Some macros change the layout of a struct: `CANON_ARENA_DEBUG`,
`CANON_LIFETIME_DEBUG`, `REGION_MAX_CLEANUP`, `CANON_NO_REGION_PARENT`,
`DIAG_MAX_FRAMES` and `DIAG_MAX_MSG_LEN`. Set them for the whole program, on
the compiler's command line, never in one file:
where two files see two layouts, one writes past the other's struct, or a hook
that one registers the other never finds, and no compiler or linker says so.

`borrowed()` comes from `core/ownership.h`, which `core/arena.h` does not
include. `main` is the one place where a failure becomes an exit status,
`EXIT_SUCCESS` or `EXIT_FAILURE`; `get_err` copies the Error out and says
whether there was one, so no `unwrap_err` can meet a success.

```sh
cc -std=c99 -I path/to/Canon-C -I . main.c
```

With CMake: `target_include_directories(your_target PRIVATE path/to/Canon-C)`.
The repository's own `CMakeLists.txt` builds Canon-C's tests, and has no
target to link yet; one, with `find_package` and a pkg-config file, waits
for a stable release (`docs/for-future.md`, "Package managers").

### From C++

Canon-C is a C99 library, and a C++17 program can include the same headers
and call the same functions. There is no C++ library on top of it
(`docs/design-decisions.md`, API-005). CI compiles the tests as C++17, C++20
and C++23 and runs them (`21 · C++`).

```cpp
/* main.cpp */
#define CANON_CONTRACT_IMPL
#include <cstdio>
#include <string>
#include "util/parse.h"
#include "util/str/str_view.h"

/* The number after the '=' of "name=number", or why there is none. */
static result_i64_Error number_of(const std::string& line)
{
    const str_t text = str_from(line.data(), line.size());   /* a view: line keeps the text */
    const option_usize at = str_find_char(text, '=');
    if (option_usize_is_none(at)) {
        return result_i64_Error_err(ERR_NOT_FOUND);
    }
    return parse_i64(line.c_str() + option_usize_unwrap(at) + 1, nullptr);
}

int main()
{
    const result_i64_Error celsius = number_of("water=21");

    /* A lambda that captures nothing is a function pointer. */
    const result_i64_Error fahrenheit =
        result_i64_Error_map(celsius, [](i64 c) { return c * 9 / 5 + 32; });

    std::printf("water: %d F\n", static_cast<int>(result_i64_Error_unwrap_or(fahrenheit, 0)));
}
```

```sh
c++ -std=c++17 -I path/to/Canon-C main.cpp
```

What a C++ program should know:

- **Values are copied byte for byte**, as in C. A container or a Result of
  `std::string`, or of another type whose copies run code of its own, does
  not compile: the message says that the type "must be trivially copyable".
  Nor does a macro or a slice function of `algo/` that moves such elements,
  `ALGO_SORT_TYPED` for one. An Option may hold one.
- **The library's macros have no namespace.** `require`, `ensure`, `panic`,
  `owned` and `borrowed` are taken, for a class's own functions too.
  `unreachable()` alone is not defined in C++, whose standard library has a
  function of that name: write `canon_unreachable()`.
- **Memory from an arena** is a `void*`, which C++ does not convert by
  itself. `arena_alloc_type(&arena, T)` and `arena_alloc_array(&arena, T, n)`
  give a `T*`.
- **Callbacks are function pointers.** What a lambda would capture goes
  through `ctx`, where the function has one.
- **A contract's handler may throw**, if every function between the failed
  check and the `catch` is compiled as C++.
- **C and C++ files in one program** share the library's types and
  functions. The headers need no `extern "C"` around them.
  `CANON_CONTRACT_IMPL` goes in one file of the whole program, of either
  language.
- **Visual C++ wants the types first.** `DECLARE_VEC(T)`, and each other
  `DECLARE_` macro whose functions return `T` or its Option, goes after both
  are defined: it refuses a function with a C name that returns a type it
  knows by name alone (error C2526).
- **On Windows**, `util/file.h` and `util/stopwatch.h` include
  `<windows.h>`: define `NOMINMAX` if the program uses `std::min` or
  `std::max`.
- **Warnings**: none at `-Wall -Wextra -Wpedantic`, nor at Visual C++'s
  `/W4`. A stricter set, with `-Wold-style-cast` for one, warns of what C++ would write otherwise: give
  the compiler Canon-C's folder with `-isystem` in place of `-I`, or CMake
  the word `SYSTEM`.
- **What is proved is the C.** Frama-C, the MISRA checker and CompCert read
  the headers as C. A C++ compiler reads the same functions but for a few
  words, in `core/primitives/types.h` ("C++") and where a header tests
  `__cplusplus`; there, the tests are the evidence.
