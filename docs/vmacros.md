# Macro-Module Verification & Coverage (`vmacros/`)

> **Status (2026-12-29, VERIFY-381): every multi-file macro module has its
> driver.** The fourteen, option, result, vec, deque, hashmap and `algo/`'s
> nine, are each proved through one: the first five by the jobs of `5` and `6`,
> the nine by a family each of `7 · Proofs: -CC`. Beside them the tree holds
> two interposition drivers (bitset, range.h), four for contracts written in
> place under `-CC` (vec_range.h, vec_fmt.h, stack.h, array.h), compare.h's
> order's, the nine `*_cc_experiment.h` of `7`, and fourteen cover TUs, the last
> four since VERIFY-382. The Status table, at the end, gives each module's
> figures, which `8 · Records` compares with the pins.
>
> The mechanism began with `option` (VERIFY-014, 189/223, CI #1067; MCDC-006)
> and `result` (VERIFY-015, 185/215, CI #1090; MCDC-007), whose attribution
> runs answered the question this file was first written around: a macro's
> conditions are the instantiating TU's, so that a cover TU recovers them and a
> narrower filter would not ("Before building the cover TUs", below). What
> follows was written as the modules landed, one at a time, and keeps its
> dates.

## Why this exists: macro modules are the exception

Canon-C's verified core stack (`checked.h` through `region.h`, plus
`semantics/error.h`) is annotated and proved **in place**: each is a header of
`static inline` functions with real bodies, and `frama-c -wp` is pointed
directly at the header, while MC/DC is measured directly from the module's test.
That works because those headers contain **concrete functions** to annotate and
cover.

Canon-C's generic modules do not. They implement generics through **macro
templates** — a module's functions are emitted by macros only when a concrete
type is instantiated — so before instantiation there is no function to annotate,
and ACSL written inside a macro body is stripped by the preprocessor before the
macro ever becomes a function. These macro modules are the **exception** to the
in-place approach, and `vmacros/` is the out-of-tree mechanism that handles them
without modifying a single line of shipped code.

## The `vmacros/` tree

```
vmacros/
├── vdrivers/     WP proof drivers (*_verify.h)  — read by frama-c -wp, never compiled
└── coverage/     MC/DC coverage TUs (*_cover.c) — compiled only by the coverage job
```

**`vdrivers/` serves WP. `coverage/` serves MC/DC.** A driver is read as a header
by `frama-c -wp` and is never compiled or executed. MC/DC condition coverage is a
separate concern with a separate artifact — a per-module
`vmacros/coverage/<module>_cover.c` — for the subset of modules that need it.
Both are fed by the **same one instantiation** of the real shipped macros. The
two are split into two subdirectories on purpose: it makes the build-isolation
rule (below) trivial to enforce — `vdrivers/` is touched only by WP,
`coverage/` only by the coverage job.

Nothing in the library includes anything from `vmacros/`. It is a proof and
coverage harness, analogous to a test tree, that lives outside the layered
module tree (`core/primitives/ → core/ → semantics/ → data/ → algo/ → util/`).

One driver exists per multi-file macro module. There are **14** such modules
across three layers, listed in the tables below, all landed: option, result,
vec, deque and hashmap by VERIFY-055, and the nine algo/ modules with
VERIFY-374.

---

## Why the split exists: Shape A vs Shape B

A macro module's *structural shape* — not its layer, not "macro vs non-macro" —
determines what each tool can see, and therefore which artifacts it needs. This
is the single fact that governs everything below.

**Shape A — written-out bodies in `_impl.h`.** The function body is real source
lines in the `_impl.h` file. The *name* may be mangled and the *types* may be
macro parameters, but the body is written out. Examples: `map_impl.h`'s
`algo_map` (`ALGO_MAP_LINKAGE void algo_map(...) { ... for (...) ... }`),
`hashmap_impl.h`'s `HM_INSERT_` (full body with its `&&`/`||`/loop conditions on
real lines).

**Shape B — expression-macro bodies.** The body exists only as a macro that
expands at the instantiation site. Example: `option_impl.h`'s
`IMPL_OPTION_FILTER` is `{ return ((_o).has_value && (_pred)(...)) ? ... }`.
There is no `option_int_filter` anywhere in `option_impl.h` — it comes into
being only when `DEFINE_OPTION_FUNCTIONS(static inline, int)` expands inside a
`.c` file.

This distinction is the whole story for both tools, because **a Shape-B body has
no analyzable lines until some TU instantiates it:**

- **WP** verifies concrete functions. Shape-A headers go straight to `frama-c
  -wp` (this is what `4`'s jobs do). Shape-B headers are
  only macros until instantiation, so WP needs a **driver** to instantiate a
  concrete type for it to prove. (`option_verify.h` is the first such driver;
  see semantics/option in `verification.md`.)
- **MC/DC** (`gcc -fcondition-coverage` → `gcov-14 --conditions`) attributes
  each condition to the file the line resolves to **after preprocessing**. For
  Shape A the line is in `_impl.h`, so the condition is attributed there,
  survives the coverage pipeline's `/test/` exclusions, and **already appears**
  in the MC/DC table. For Shape B the line resolves to the **instantiation
  site** — today the module's `_test.c` — so the condition is attributed to a
  `/test/` path and is then deleted by `grep -v "/test/"` and
  `lcov --remove '*/test/*'`. The conditions are measured and then thrown away.
  (Confirmed on the `option` run — see "Before building the cover TUs" below.)

So Shape-A modules need nothing extra for either tool. Shape-B modules need a
driver (for WP) **and** a cover TU (for MC/DC).

### The three reasons a file is absent from the MC/DC table

When auditing coverage, a file missing from the condition-coverage table is
missing for one of three reasons. They do **not** share a fix — bucket every
absent file before applying any remedy.

1. **No conditions to cover.** Pure data/typedef/straight-line headers (e.g.
   `sizes.h`, `types.h`, much of the `*_mangle.h` files) contain zero
   `&&`/`||`/`?:`/`if`. They will never appear in a condition table because there
   is nothing to measure. MC/DC is *vacuously complete*. The correct artifact is
   a one-line note in the coverage documentation ("no conditions; nothing to
   measure") — **not** a coverage row and **not** a driver.

2. **Shape-B expression-macro bodies.** `option`, `result`, `vec`, `deque`,
   `fold`. They *have* conditions and the `_test.c` files *do* exercise every
   path, but the conditions are attributed to the excluded `_test.c` and filtered
   out. This is a **measurement** problem, not a test problem — the tests are
   complete. This is the bucket the cover-TU pattern below closes. (`option` is
   the first one closed.) The single-file macros below were of this bucket too,
   and nothing here said so, until VERIFY-382 gave them cover TUs: `dynvec.h`'s
   and `smallvec.h`'s, whose tests were not complete, `typed_cover.c` for five
   that make functions at a type, and `callsite_cover.c` for those that expand
   where they are used.

3. **Never instantiated in any TU.** No test instantiates the module, so there is
   no `.gcda` and nothing to attribute anywhere. Canon-C has a `_test.c` for
   every module, so this bucket should be empty — but confirm it when auditing
   rather than assuming.

Chasing 100% on a Reason-1 file is chasing something that does not exist. Only
Reason-2 files get a cover TU.

---

## The three artifacts per Shape-B module

The instantiation a Shape-B module needs for WP is the **same** instantiation it
needs for MC/DC — one instantiation, two consumers — but the consumers take it
in two different forms, so a Shape-B module has **three** files with three
distinct jobs. Do not collapse them.

| File                  | Path                  | Consumer       | Role                                                                 |
|-----------------------|-----------------------|----------------|---------------------------------------------------------------------|
| `<module>_test.c`     | `test/...`            | ctest          | Functional test. Asserts correctness. Stays as-is; owns nothing new.|
| `<module>_verify.h`   | `vmacros/vdrivers/`   | `frama-c -wp`  | ACSL contracts on concrete prototypes + real-macro instantiation. Read as a header; never compiled. |
| `<module>_cover.c`    | `vmacros/coverage/`   | gcov           | `#include`s the driver, or makes the same instance itself, and executes each generated function once. Compiled from a **non-`/test/`** path so its conditions survive the filter. |

Why three and not two: WP can consume a bare header (it preprocesses and proves
in place), but **gcov can only attribute conditions on lines a TU actually
compiles and runs** — a header is not a TU. The `_cover.c` is the executed `.c`
that gives the Shape-B conditions a home gcov keeps. Because it lives under
`vmacros/coverage/` rather than `test/`, the macro-generated conditions are
attributed to `vmacros/coverage/<module>_cover.c`, which the pipeline's
exclusions do **not** delete; and because it *runs* the functions, gcov records
real outcomes instead of `0/N`. `option_cover.c` is the first realized instance:
it measured 96.7% (29/30) at CI #1072, and all 32 since VERIFY-402 (MCDC-006).

**This is not a second source of truth.** `<module>_cover.c` instantiates the
**real shipped macros**, by the driver that it `#include`s, as `result_cover.c`
does, or itself, as `option_cover.c` and `vec_cover.c` do. It is a second *caller*
of the same generated functions, not a reimplementation. There remains exactly
one source of truth — the shipped macro — exercised by two callers (`_test.c`
and `_cover.c`). The integrity rule below is preserved.

### Minimal shape of a cover TU

```c
/* vmacros/coverage/option_cover.c — NOT under test/, so not filter-excluded */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
CANON_OPTION(int)                             /* the real macros, at the driver's type */

int main(void) {
    /* Call each generated function once so gcov records its conditions.
     * Inputs only need to toggle each condition outcome; correctness is
     * already asserted by option_test.c — this TU is for attribution. */
    option_int s = option_int_some(1), n = option_int_none();
    (void)option_int_is_some(s); (void)option_int_is_none(n);
    /* ... one call per generated function, both outcomes of each condition ... */
    return 0;
}
```

(Often derivable by stripping the `EXPECT` harness out of the existing
`_test.c`. The shipped `option_cover.c` follows exactly this shape, plus a few
scaffolding helpers — `half_if_even`, `observe_opt`, and a contract handler that
leaves by `longjmp` — to toggle the combinator predicates; the scaffolding has 6 of
the file's 32 condition outcomes, and the other 26 are generated: they stand in this
file, which makes the instance itself. See MCDC-006.)

### Where the recovered conditions land (attribution nuance)

gcov attributes a macro expansion's conditions to the file containing
the **expansion site**. When the cover TU takes its instantiation from
the driver `#include` — the literal one-instantiation-two-consumers
form, and the recommended one — the `DEFINE_<MODULE>_FUNCTIONS` line
sits inside `vmacros/vdrivers/<module>_verify.h`, so the generated
conditions are attributed to the **driver header**, and only the TU's
own scaffolding conditions to `vmacros/coverage/<module>_cover.c`. Both
paths are outside `test/` and survive the filter, so the measurement is
identical either way — but the per-file coverage table's row for the
module's generated conditions is the *driver header*, and regression
diagnosis must read `<module>_verify.h.gcov`, not only
`<module>_cover.c.gcov` (the CI per-line debug steps dump both).

result established this on its landing run: `result_verify.h` owns the
22 generated outcomes (22/22), `result_cover.c` its 6 scaffolding
outcomes (6/6) — MCDC-007, finding 2. Record the per-module ownership
split when each cover TU lands. option's 26 generated outcomes stand in
`option_cover.c`, which makes the instance itself (`tools/coverage/pins.txt`
names the file of each).

### Two hard requirements on the cover TU

1. **Same `-D` flags as the WP run.** The driver is written for the WP build,
   which compiles under `-DCANON_NO_REQUIRE -DNDEBUG`. Under that flag
   `require_msg` expands to `((void)0)`, so the NULL-guard branches disappear and
   are neither proved by WP nor counted by gcov. The coverage job already defines
   `-DCANON_NO_REQUIRE` for exactly this reason — to keep MC/DC measuring the
   same code WP proves. **A cover TU MUST be compiled with the same
   `-DCANON_NO_REQUIRE -DNDEBUG`.** Compiled without it, the `require_msg`
   branches reappear as conditions, the cover TU's condition count no longer
   matches the driver's WP goal set, and the two evidence streams silently
   diverge. State this in the cover TU's CMake target; do not leave it implicit.
   (option showed why this matters: `option_int_expect`'s panic-on-absent
   branch, which calls the handler whatever the flag, was the one MC/DC outcome
   left until a handler that leaves by `longjmp` took it (VERIFY-402).)

2. **Build isolation.** `vmacros/vdrivers/*_verify.h` is read **only** by
   `frama-c -wp` and must never be compiled into a test or coverage binary (its
   `static inline` definitions would collide with the same functions instantiated
   elsewhere in the link). `vmacros/coverage/*_cover.c` is compiled **only** in
   the coverage job and must be excluded from the `build`, `valgrind`, `fuzzing`,
   and `lifetime-debug` targets. Neither `vmacros/vdrivers/` nor
   `vmacros/coverage/` may be swept into a globbed source root — a `.c` is far
   more likely than a `.h` to be picked up by an accidental `file(GLOB ...)`,
   which would add a duplicate definition of every generated function. Add them
   as explicit, job-gated CMake targets.

---

## Which modules get which artifact

Shape is **confirmed** for `option`/`result`/`vec` (B) and `map`/`hashmap`
(A) by reading their `_impl.h` and, for the B modules, by their attribution
runs. For the rest it is **provisional** — inferred from presence/absence in
the MC/DC table — and is confirmed per-module by the attribution debug run
(see "Before building the cover TUs" below) before its cover TU is built.
`option`'s, `result`'s, and `vec`'s attribution runs have all been performed
and confirmed; `deque`'s and `fold`'s cover TUs gave the same answer, their
conditions at the TU's own lines (MCDC-011, MCDC-023).

**Cover TUs needed (Shape-B): five —** `option` (✅ landed), `result`
(✅ landed), `vec` (✅ landed), `deque` (✅ landed), `fold` (✅ landed, VERIFY-374). `bitset` is
verified but needs none: it is a non-macro header measured directly (see
the interposition note under data/ below). The nine Shape-A modules already surface in the MC/DC table via
their `_impl.h` bodies and get **no** cover TU. `fold` is the one algo module
absent from the table (its siblings all appear), which is why it is the only
Shape-B entry in the algo layer. Since VERIFY-374 the typed functions that
the other eight modules' macros make, Shape B too, have a cover TU of their
own, `algo_typed_cover.c`.

### semantics/ (2)

| Driver            | Verifies module     | Shape          | Cover TU (MC/DC)                    |
|-------------------|---------------------|----------------|-------------------------------------|
| `option_verify.h` | `semantics/option/` | B (confirmed)  | ✅ `vmacros/coverage/option_cover.c` (landed, 100%, 32/32 since VERIFY-402, MCDC-006) |
| `result_verify.h` | `semantics/result/` | B (confirmed)  | ✅ `vmacros/coverage/result_cover.c` (landed, 100%, 28/28, MCDC-007) |

### data/ (9)

| Driver              | Verifies module  | Shape            | Cover TU (MC/DC)                 |
|---------------------|------------------|------------------|---------------------------------|
| `vec_verify.h`      | `data/vec/`      | B (confirmed)    | ✅ `vmacros/coverage/vec_cover.c` (landed, 98.8%, 158/160 since VERIFY-429, 157/160 since VERIFY-062, MCDC-010) |
| `deque_verify.h`    | `data/deque/`    | B (confirmed)    | ✅ `vmacros/coverage/deque_cover.c` (landed, 100%, 82/82, MCDC-011) |
| `bitset_verify.h`   | `data/bitset.h`  | **Interposition** — see below | — not a cover TU; `bitset.h` is measured directly (144/144 since VERIFY-403, MCDC-012) |
| `vec_range_verify.h` | `data/vec/vec_range.h` | B, in-place under `-CC` | ✅ `vmacros/coverage/vec_range_cover.c` (90.5%, 38/42, MCDC-017) |
| `vec_fmt_verify.h`  | `data/vec/vec_fmt.h` | B, in-place under `-CC` | ✅ `vmacros/coverage/vec_fmt_cover.c` (100%, 26/26, MCDC-018) |
| `stack_verify.h`    | `data/stack.h`   | B, in-place under `-CC` | ✅ `vmacros/coverage/stack_cover.c` (5/6, MCDC-019; the miss is dead) |
| `array_verify.h`    | `data/array.h`   | B, in-place under `-CC` | ✅ `vmacros/coverage/array_cover.c` (43/46, MCDC-020; the three misses are dead; 42/46 until VERIFY-087) |
| `hashmap_verify.h`  | `data/hashmap/`  | A (confirmed)    | — measured in place via `hashmap_test.c` (`hashmap_impl.h` 94/96 since VERIFY-356, MCDC-021; 65/92 at first); since VERIFY-054 the table also has `hashmap_range.h` and `hashmap_fmt.h`, which no test built before, and which the driver does not include |
| `range_verify.h`    | `data/range.h`   | **Interposition**, as bitset: it supplies a contracted `option_isize` (VERIFY-028 F3) | — not a cover TU; `range.h` is measured directly (62/62 since VERIFY-402, MCDC-015) |

#### A third kind of driver: interposition (bitset, VERIFY-020)

`bitset_verify.h` is in `vmacros/vdrivers/` but is **not a Shape-B
driver**, and reading it as one would be wrong in both directions.

`data/bitset.h` is a plain non-macro header. Its 32 functions carry
their ACSL **in place**, like `borrow.h` and `diag.h`, and its
conditions attribute to `data/bitset.h` itself in the MC/DC table — so
it needs no cover TU and gets none.

What it does need is one thing a Shape-B driver also provides, for a
different reason. `bitset.h` self-instantiates `option_usize` (finding
F3, fixed at 19febec) so that frama-c can be handed the header
directly. But the header's own instantiation is **uncontracted**, and
`bitset_find_*_option` call into it. The driver's entire job is to
`#include` a *contracted* `option_usize` first, so the wrappers' call
sites have specifications to discharge against. It contracts none of
bitset's functions.

The consequence for the residual accounting is worth stating: the
32-goal `option_usize` arm in VERIFY-020 is **inheritance**, exactly as
in deque, not a fresh instantiation as in vec — the instantiation-identity
rule's third data point, and the first where the inherited generic
arrives through a driver that exists solely to supply it.

**A driver in `vdrivers/` therefore answers "what does WP need in this
translation unit?", not "is this module Shape B?"** Those two questions
had the same answer for the first four drivers and do not here.

### algo/ (9)

| Driver              | Verifies module   | Shape            | Cover TU (MC/DC)          |
|---------------------|-------------------|------------------|---------------------------|
| `map_verify.h`      | `algo/map/`       | A; its typed functions B | via `map_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `filter_verify.h`   | `algo/filter/`    | A; its typed functions B | via `filter_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `fold_verify.h`     | `algo/fold/`      | B                | ✅ `vmacros/coverage/fold_cover.c` (14/14, MCDC-023) |
| `find_verify.h`     | `algo/find/`      | A; its typed functions B | via `find_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `any_all_verify.h`  | `algo/any_all/`   | A; its typed functions B | via `any_all_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `sort_verify.h`     | `algo/sort/`      | A; its typed functions B | via `sort_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `search_verify.h`   | `algo/search/`    | A; its typed functions B | via `search_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `unique_verify.h`   | `algo/unique/`    | A; its typed functions B | via `unique_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |
| `reverse_verify.h`  | `algo/reverse/`   | A; its typed functions B | via `reverse_impl.h`; ✅ `vmacros/coverage/algo_typed_cover.c` (MCDC-022) |

Two more verify no module (VERIFY-388). `algo_lemmas_verify.h` has WP prove the
lemmas of the `algo_*_lemmas.h` files that these include, which it does not where
it is given functions by name; `algo_counted_verify.h` proves the axiom that one
of them states.

### util/ (11)

Nine headers of `util/` have a driver since VERIFY-390, which includes the header
and, for four of them, lemmas: `crc_verify.h`, `parse_verify.h`,
`random_verify.h`, `stopwatch_verify.h`, `str_view_verify.h`, `str_verify.h`,
`str_split_verify.h`, `str_join_verify.h` and `intern_verify.h`; and
`cstr_join_verify.h` is `str_join.h`'s second. They make no function: each of `util/`'s is an ordinary one, whose contract stands above it
(Shape A), and whose MC/DC its own test measures. `util_lemmas_verify.h` has WP
prove the lemmas of the `str_*_lemmas.h`, `cstr_join_lemmas.h`,
`stopwatch_lemmas.h` and `intern_lemmas.h` files; and `intern_alike_verify.h`
proves the axiom that the last of them states (VERIFY-406).

The `data/vec/` and `data/hashmap/` modules carry optional 6th/7th-file
extensions (`_range`, `_fmt`) that depend on other modules (range.h,
stringbuf.h, vec.h). Whether those extension functions are verified within the
same driver or deferred is decided per-module when that driver is built; the
core decl/impl/defn surface is verified first regardless. **vec's decision
(VERIFY-018)**: the `_range`/`_fmt` extensions are deferred — the driver
verifies the core surface only. The three `DEFINE_VEC_SLICE` facade views
(`as_slice`/`as_slice_full`/`as_bytes`) are **measured** in the cover TU
(12 of MCDC-010's outcomes), and since VERIFY-369 proved at `int` by a
`-CC` family of their own, `vec_slice`, their contracts in the macro's body:
every goal but one, that the elements' bytes are readable in `as_bytes`'s call,
which CBMC checks (`tools/cbmc/vec_slice.c`).

The deferral has a cost, now demonstrated once: `vec_range.h`'s
`extend_from_range` had **no tests at all**, and when range.h's `range_len`
under-reported wide ranges (VERIFY-028 F1) its capacity check passed and its
loop wrote past the buffer — a memory-safety defect reachable through the
public API (VERIFY-028/029 **F5**). It is fixed (the loop is bounded by the
same count the capacity check used) and regression-tested in `vec_test.c`,
but the extension is still outside every WP translation unit. range.h itself
is now verified (VERIFY-030), which removes the dependency's side of the
risk; the extension's own side remains deferred.

> **Note (2026-11-03).** Both of vec's extensions have since become units of
> their own: `vec_range.h` (VERIFY-041, `frama-c-vec-range`), whose
> `extend_from_range` is now proved, and `vec_fmt.h` (VERIFY-042). The
> paragraph above is as of the deferral. hashmap's decision (VERIFY-055):
> its driver includes `hashmap.h` alone, so `hashmap_range.h` and
> `hashmap_fmt.h` are deferred. They are tested and measured (MC/DC 16/16
> and 17/18 then, 18/18 now), and CBMC checks them since VERIFY-412; they are
> not proved.

### Instantiation-identity rule (from the VERIFY-018 reconciliation)

Composing a Shape-B module and instantiating one are **different acts
with different evidence obligations**:

- A driver that **re-includes a substrate module's own verification
  driver** (option in vec's TU) imports the verified instance. Its
  residual set propagates byte-identically (modulo the memory-model
  prefix if the models differ) — machine-diffed 34/34 for the vec
  edge, `-wp-split` fragment indices included.
- A driver that **instantiates the family at a new type pair**
  (result(Bool, Error) in vec's TU — VERIFY-015's home unit verifies
  (int, VErr)) creates a **new verification subject**. Expect the
  family's residual *profile*, not its residual *set*: the vec edge
  reproduced the combinator-dispatch profile 20/20 at
  family/count/split granularity, dropped the 8 assigns goals the
  driver's lighter contracts never emit, and added 2 union get_*
  mem-access goals (attribution open — VERIFY-018 F4). Either attach
  the family's **full home contract set** to the new instance (making
  it comparable clause-for-clause) or record the reduced surface
  explicitly at driver-review time.

**Since then**: deque's driver followed the rule (VERIFY-019), and each that
composes a module does: its header says, before the run, which arms are
inherited (re-included verified instances) and which are fresh
instantiations, as the cover TUs do for the conditions that they expect to
miss.

### Single-file macro families — their disposition

The following are also macro-templated but live in a **single file** rather than
the multi-file split, so they are a distinct category, and each was decided by
itself (annotated in place where a non-macro surface exists, given a driver of
its own, or document-only per the existing macro-disposition rule):

> **Decided (2026-12-25, the author's answer).** Of those still open,
> `DEFINE_PRIORITY_QUEUE`'s 17 typed functions get contracts in the macro's
> body and a proof at `int`, as the stack's have; `9 · Probes` tries them
> first (VERIFY-360). The others stay as they are: `DEFINE_OWNED`,
> `DEFINE_BORROWED` and `CANON_DROP` are checked by CBMC and not proved by WP;
> `RANGE_FOR` and the `DIAG_*` wrappers, which expand at their call around
> verified functions, are documented and tested.

> **Note (2026-11-01).** For four of them the decision has since been made.
> Three (slice, stack, array) have contracts written in the macro body and
> proved under `-CC` (VERIFY-025), through a driver that instantiates the
> family. The queue wraps deque's verified functions and was reviewed
> without a unit of its own (VERIFY-051). The list marks which. The rest
> are still open.

> **Note (2026-12-14, VERIFY-258).** Five, not four: `DEFINE_BORROWED_SLICE`
> was one of VERIFY-025's six families, and the `-CC` workflow proves its
> contracts at `i32` (family borrow), as it proves `DEFINE_SLICE`'s; its
> entry called it open until VERIFY-258. Two entries are added, open:
> `DEFINE_PRIORITY_QUEUE` and `RANGE_FOR`, which `verification.md` and the
> priority queue's proof job called parked here without this list naming
> them.

- `DEFINE_SLICE` in `core/slice.h` — since VERIFY-025 its contracts are in
  the macro body and proved under `-CC` (the `-CC` workflow, family slice)
- `DEFINE_OWNED` / `DEFINE_BORROWED` / `CANON_DROP` in `core/ownership.h` —
  no contract; CBMC checks the eight functions the two `DEFINE_` macros
  generate, at `i32` (VERIFY-228)
- `DEFINE_ARRAY` in `data/array.h` — contracts in the macro body, proved
  under `-CC` by `frama-c-array` (VERIFY-052, enforced)
- `DEFINE_QUEUE` / `DECLARE_QUEUE` in `data/queue.h` — `DEFINE_QUEUE`'s
  contracts are in the macro body, in the terms of a queue, proved under `-CC`
  from the deque's (the `-CC` workflow, family queue; VERIFY-413). Until then
  the wrappers were reviewed on the light treatment (VERIFY-051)
- `DEFINE_STACK` / `DECLARE_STACK` in `data/stack.h` — `DEFINE_STACK`'s
  contracts are in the macro body, proved under `-CC` by `frama-c-stack`
  (VERIFY-049, enforced)
- `DEFINE_BORROWED_SLICE` in `semantics/borrow.h` — since VERIFY-025 its
  contracts are in the macro body and proved under `-CC` (the `-CC`
  workflow, family borrow); borrow.h's **non-macro** surface (24
  functions) is WP-verified in place (VERIFY-016)
- `DEFINE_PRIORITY_QUEUE` in `data/priority_queue.h` — its 17 typed
  wrappers over the 24 functions verified in place (VERIFY-022); since
  VERIFY-369 their contracts are in the macro body and proved at `int` under
  `-CC` (the `-CC` workflow, family pq), every goal but eight, that an `int`'s
  bytes are valid or apart from the queue's, in six functions CBMC checks
  (`tools/cbmc/pq_typed.c`); since VERIFY-427 they say that the queue stays in
  order
- `RANGE_FOR` in `data/range.h` — a call-site loop macro beside the 15
  functions verified in place (VERIFY-028 to VERIFY-030)
- `DIAG_PUSH` / `DIAG_PUSH_FMT` / `DIAG_RETURN_IF` / `DIAG_PROPAGATE`
  in `semantics/diag.h` — note: these are **call-site expansion
  wrappers** (capturing `__FILE__`/`__LINE__`/`__func__`, formatting,
  or guard-and-return around `diag_push`) rather than
  type-instantiating families, so they have even less verifiable
  surface than the `DEFINE_*` entries: their bodies are argument
  plumbing plus a call into the verified function. diag.h's
  **non-macro** surface (13 functions) is WP-verified in place
  (VERIFY-017) — the slice.h/borrow.h structure, completing the
  semantics/ layer — and the wrappers are exercised by
  `test/semantics/diag_test.c`; their conditions measured through the
  test TU are stamped to the `/test/` path and filtered (the known
  single-file attribution), which is acceptable here because the
  wrapped logic they add (one `if` each in `DIAG_RETURN_IF` /
  `DIAG_PROPAGATE`) is caller-side control flow, not library
  computation. Document-only (2026-12-25); measured since VERIFY-382,
  with the other macros that expand at their use, in `callsite_cover.c`
- `DEFINE_DYNVEC` in `data/convenience/dynvec.h` and `DEFINE_SMALLVEC` in
  `data/convenience/smallvec.h` — no contract, reviewed on the light
  treatment (VERIFY-053): vectors that allocate as they grow. Tested, fuzzed,
  since VERIFY-382 measured, in `dynvec_cover.c` and `smallvec_cover.c`,
  and since VERIFY-387 checked by CBMC, each function they make

These are listed for completeness but are **out of scope for the initial
`vmacros/` rollout**, which targets the 14 multi-file modules above.

---

## Why this mechanism has to exist (WP detail)

Canon-C implements generics through **macro templates**. A module such as
Option is split across five files (`option_decl.h`, `option_impl.h`,
`option_defn.h`, `option_mangle.h`, plus the user-facing `option.h`), and the
actual functions are emitted by macros — `IMPL_OPTION_*`, `DEFINE_OPTION_*` —
only when a concrete type is instantiated with `CANON_OPTION(T)`.

This creates a hard problem for formal verification:

1. **There is no function to annotate.** Before instantiation, the shipped
   headers contain only macros. WP verifies concrete functions; it has nothing
   to act on until a type is instantiated.

2. **You cannot annotate the macro bodies.** ACSL annotations are C comments.
   The C preprocessor removes comments in translation **phase 3**, *before* it
   expands macros in **phase 4**. Any `/*@ ... */` written inside an
   `IMPL_OPTION_*` or `DEFINE_OPTION_*` macro is therefore deleted before the
   macro ever becomes a function. WP never sees it. This is a property of the C
   standard's translation order, not a Frama-C limitation, and it is the same
   reason the project's macro-disposition rule (see the DEFINE_SLICE precedent
   in `verification.md`) records macro bodies as "documented but not directly
   WP-verified."

   > **Correction (2026-09-16, VERIFY-025).** True for `cpp -C`, Frama-C's
   > default. GCC's `-CC` keeps comments through macro expansion, and
   > `-cpp-extra-args="-CC"` is enough for Frama-C 29 to parse and WP to
   > prove contracts written inside `IMPL_*`/`DEFINE_*` bodies. The driver
   > pattern below still stands — it is the right tool for per-instantiation
   > proofs and for the MC/DC cover TU — but it is no longer the only way to
   > verify a macro family. Six families have moved their contracts into the
   > macros; the bare `*_cc_experiment.h` drivers instantiate them with no
   > prototypes. Under `-C` nothing here changes.

   > **Note (2026-10-16, VERIFY-039 G11).** The `DECLARE_*` macros, for
   > separate compilation, carry no contract in any family (option, result,
   > vec, deque, and `queue.h`'s and `stack.h`'s), under `-C` or `-CC`. A
   > client verified against the declarations alone gets the Frama-C
   > kernel's generated defaults: a frame guessed from the parameters and, in
   > Frama-C 29, termination and no exit. For option's and result's
   > combinators, called with a callback that writes, loops or exits, those
   > defaults are false, and a client's postconditions can be proved from
   > them, with only the kernel's warning that the declaration has no
   > specification. A client that needs proofs verifies against the
   > definitions, in its own translation unit under `-CC`, or interposes a
   > driver as below.

The verification driver resolves both problems without modifying a single line
of shipped code. The *same* "no analyzable lines until instantiation" property
is what blinds MC/DC for Shape-B modules — which is why the cover TU exists.
`option_verify.h` (WP) and `option_cover.c` (MC/DC) are the first realized pair.

## How a verification driver works

Each driver does exactly three things, in order:

1. **Instantiate a concrete type from the real, unmodified module headers.**
   The driver `#include`s the actual shipped `_decl.h` and `_defn.h` and
   instantiates one representative type (e.g. `option_int`). The struct and
   function *bodies* are produced by the real macros — the same code a user
   compiles.

2. **Attach ACSL contracts to concrete prototypes.** Between the type
   instantiation and the body generation, the driver declares contracted
   prototypes for the generated functions:

   ```c
   /*@ assigns \nothing;
       ensures \result == o.has_value; */
   bool option_int_is_some(option_int o);
   ```

   The contract sits on a real declaration, outside any macro, so the
   preprocessor leaves it intact.

3. **Let the macros generate the bodies.** `DEFINE_OPTION_FUNCTIONS(static
   inline, int)` (etc.) then emits the real function bodies.

Frama-C's linking step **merges a contract on a declaration onto the matching
definition** — documented behaviour: *"if there are multiple ACSL
specifications for a given function, they are merged; in particular, if one
version of the function has an ACSL specification but not the other, the merged
version will have it."* So WP checks the **macro-generated body against the
contract** written on the prototype. This is exactly what `option_verify.h` does;
it proved 189/223 (VERIFY-014), with the 34 residuals all on the six combinators
that dispatch a caller-supplied function pointer (no `calls` clause for an
arbitrary callee; `\valid_function` unimplemented in Frama-C 29).

> **Correction (2026-10-16, VERIFY-039 G11).** The 34 residuals were not a
> verifier limit. Two were contract.h's handler pair, and the combinators'
> own 32 were false for calls the contracts admitted. The contracts required
> nothing of the callback's pointer and stated an empty frame, and WP 29's
> default clauses termination and no exit, for every callback, which an
> invalid pointer, or a callback that loops, exits or writes, falsifies. G11
> repaired the contracts: they require a valid function where one is called,
> and claim termination, no exit and an empty frame only where nothing is
> called. `option_verify.h` proves 222/230. Its 8 unproved goals are the
> handler pair and 6 run-time checks that the pointer is a valid function,
> now true for every admitted call and unproved because WP 29 does not
> implement `\valid_function`. `result_verify.h`'s 28 were the same, and it
> proves 207/215.

> **Correction (2026-10-20, VERIFY-039 G14).** The handler pair among the 8
> was false as written: the default handler's loop invariant was `\false`, and
> its contract stated no `terminates` clause, so WP 29 checked the default,
> that it terminates, for a loop that never ends. Since c9ac146 the contract
> states `terminates \false;` and the loop carries no invariant, so no unit
> pins a handler goal. `option_verify.h` proves 222/228 and `result_verify.h`
> 207/213, each with 6 unproved, the run-time checks alone (CI #1368, held at
> CI #1373).

## The integrity property this preserves (read this before adding a driver)

A verification driver **instantiates the real shipped macros**. It must **never**
be a hand-written, separately-maintained "verified copy" of the module's logic.

This is the rule that keeps the verification honest:

- The proof must be about the code users actually compile. Because the driver
  instantiates the real `_impl.h`/`_defn.h` macros, there is exactly **one
  source of truth**: the shipped macro. Prove the instantiation, and you have
  proved the code that runs.
- A parallel "verified" reimplementation would create **two sources of truth**
  that can silently drift. A bug fixed in the shipped macro but not the copy
  (or vice versa) would leave WP certifying code that nobody executes — which is
  worse than no proof, because it looks like assurance while guaranteeing
  nothing. **Do not do this.**

If you cannot verify a property by instantiating the real macro, the correct
outcome is a documented residual or a deliberately weak spec — not a divergent
copy. The cover TU obeys the same rule: it instantiates the shipped macros, by the
driver or itself, and is a second *caller*, never a reimplementation.
(`option_cover.c` adds only call-site scaffolding — it reimplements nothing.)

## What a driver proves, and what it does not

- **Proves:** the functional contracts of the module's operations, on the
  instantiated representative type, against the genuinely macro-generated
  bodies. This is the same strength of claim as a directly-annotated header
  (e.g. `error.h`), extended to macro-templated code.
- **Represents, does not exhaust:** verification is performed on a
  representative instantiation (typically a primitive type such as `int`, and
  where layout matters, a small struct). The claim is that the *code the macros
  generate* is correct; it is demonstrated on the chosen instantiation(s), not
  separately re-proved for every `T` a user might instantiate. This is the
  standard macro-family disposition already used in the project. (`option` is
  verified at `CANON_OPTION(int)`; `result` at `CANON_RESULT(int, VErr)`, with
  distinct T/E types so the payload union is genuinely two-typed.)

## File-placement conventions

- One driver per macro module, named `<module>_verify.h`, in `vmacros/vdrivers/`.
- Drivers `#include` the **real** module headers by relative path; they never
  copy module logic.
- Each driver instantiates the **minimum** representative type set needed to
  reach the module's behaviour (commonly one primitive; add a struct type only
  where struct layout or by-value semantics must be exercised).
- Each verified module gets a matching CI job (`frama-c-<module>`) that runs WP
  over its driver with a zero-residual (or documented-residual) enforcement
  gate, mirroring the existing per-header WP jobs. (`frama-c-option` enforces
  189/223 with 34 named residuals, as of CI #1067; `frama-c-result` enforces
  185/215 with 30, as of CI #1090. Since VERIFY-039 G11 they pinned 222/230
  and 207/215, with 8 unproved each, and since G14 they pin 222/228 and
  207/213, with 6 each.)
- **Shape-B modules only:** a cover TU `vmacros/coverage/<module>_cover.c` that
  `#include`s the driver and drives every generated function once — compiled
  **only** in the coverage job, with the same `-DCANON_NO_REQUIRE -DNDEBUG` the
  WP job uses, and kept out of every other build target and out of any globbed
  source root. See the two hard requirements above.
- Both `vmacros/vdrivers/` and `vmacros/coverage/` come into existence with
  their first real file — neither is created empty ahead of need. (Both now
  exist: `option_verify.h` and `option_cover.c` are their first occupants.)

## Before building the cover TUs: confirm the attribution

The cover-TU rollout rests on the claim that GCC attributes Shape-B conditions to
the instantiation TU (`_test.c`) rather than to `_impl.h`. That is strongly
supported by reading `option_impl.h` (Shape B) against `map_impl.h` /
`hashmap_impl.h` (Shape A), but **confirm it on one real run before building five
cover TUs.**

The confirming experiment is a report-only debug step (mirroring the existing
per-header `Debug: per-line MC/DC detail for ...` steps in the coverage job):
dump `option_test`'s raw `gcov-14 --conditions` output next to `map_test`'s as a
known-working Shape-A control, and check **which file owns the `option_int_*`
conditions**:

- If they are attributed to `option_test.c` (expected): the cover-TU pattern is
  the correct fix; roll it out per Shape-B module.
- If `option_impl.h` appears instead: the conditions are *not* lost to
  attribution — the filter is simply too aggressive — and the fix is a single
  narrower `lcov --remove` / `grep` change that recovers **all** Shape-B files at
  once, with no cover TUs at all. Far cheaper; prefer it if it applies.

Do not build the five cover TUs before this run. A one-line filter change may
close the whole bucket.

### Resolved (option, CI #1072)

The attribution run was performed on `option` and **the expected branch held**:
`option_test`'s `gcov-14 --conditions` output attributes the `option_int_*`
combinator conditions to **`option_test.c`** (the instantiation TU), not to
`option_impl.h`. The `map_test` Shape-A control behaved as its counterpart —
its conditions resolve into `map_impl.h` and survive the filter. So the Shape-B
conditions are genuinely lost to the `/test/` exclusion, the cheaper one-line
`lcov --remove` / `grep` narrowing does **not** recover them, and the cover-TU
pattern is the correct fix.

`vmacros/coverage/option_cover.c` was built on that basis and measures **96.7%
(29/30)** at CI #1072 — MCDC-006. The single miss was `option_int_expect`'s
panic-on-absent branch, which a handler that leaves by `longjmp` takes since
VERIFY-402. The 30 outcomes split as **26
generated `option_int_*` conditions + 4 cover-driver scaffolding conditions**
(`half_if_even`'s even-check and `observe_opt`'s `get`-result branch).

This is module-specific evidence, not a blanket clearance. It confirms the
*pattern* — Shape-B macro conditions attribute to the instantiation TU and need
a cover TU — and the then-remaining Shape-B modules (`result`, `vec`,
`deque`, `fold`) inherit that confirmed pattern (result's own confirming run
has since landed — see the next subsection). But each should still get the same
one-run attribution check before its own cover TU is built, since a module could
in principle write its body shape differently; the per-module confirmation is
cheap and stays in the checklist.

### Resolved (result, CI #1089)

result's per-module attribution check ran as a report-only debug step
in the same coverage run that landed its cover TU, and **the confirmed
pattern held**: `result_test`'s `gcov-14 --conditions` output
attributes all 256 of the module's measured condition outcomes to
**`result_test.c`** (the instantiation TU, covering both the
`(int, MyError)` and `(Point, MyError)` instantiations plus test
scaffolding), with `result_impl.h` owning none — so the conditions are
genuinely lost to the `/test/` exclusion and the cover TU is the
correct fix for result too.

`vmacros/coverage/result_cover.c` measures **100% (28/28)** at CI
#1089 — MCDC-007, the first *clean* Shape-B audit. No analogue of
option's `expect` ceiling exists: result's entire panic surface routes
through `require_msg` and vanishes under `-DCANON_NO_REQUIRE`, so no
panic branch survives into the measured set (the same fact leaves
result's WP run with no handler-call goals of its own — VERIFY-015).
The 28 outcomes split **22 generated `result_int_VErr_*` conditions
(attributed to `result_verify.h` — see the attribution nuance above) +
6 cover-driver scaffolding conditions (`checked_double`'s threshold and
`observe_res`'s two `get_*`-result branches, attributed to
`result_cover.c`)**, all covered.

### Resolved (vec, CI #1146)

vec's per-module attribution check ran as a report-only debug step in
the coverage job, and **the confirmed pattern held for a third
module**: `vec_test`'s `gcov-14 --conditions` output attributes all
640 of the module's test-measured condition outcomes to
**`vec_test.c`** (the instantiation TU), with `data/vec/vec_impl.h`
showing the pure Shape-B fingerprint — lines and functions but **zero
conditions** — so the conditions are genuinely lost to the `/test/`
exclusion and the cover TU is the correct fix for vec too. The
fingerprint doubles as the standing **Shape-A-drift tripwire**: if
vec_impl.h is ever restructured so conditions land on it directly,
the attribution step makes the shift visible while the cover TU and
the aggregate table would not.

`vmacros/coverage/vec_cover.c` measures **98.10% (155/158)** at CI
#1146 — MCDC-010, a ceiling entry with a new disposition mix. Like
result, vec's panic surface is `require_msg`/`ensure_msg`-only and
vanishes under `-DCANON_NO_REQUIRE`, so no panic branch survives into
the measured set — but the audit is not clean: two
guard-redundancy-infeasible outcomes (the `!checked_mul` true legs in
alloc/arena_alloc, WP-corroborated by branch-complete constructor
proofs, VERIFY-018) and one heap-environmental outcome (alloc's
`!buf`; the arena analogue IS covered via deterministic exhaustion).
All three were written down with dispositions in the TU header before
the first run and confirmed exactly. Attribution is the **third
variant**: vec_cover instantiates `DEFINE_VEC(static inline, int)`
directly (rather than including the WP driver, as result_cover does),
so the 152 generated conditions (140 `DEFINE_VEC` + 12
`DEFINE_VEC_SLICE` facade views) attribute to **`vec_cover.c`
itself**, alongside 6 scaffolding-loop conditions. One known
exclusion is in force: `slice_init` on an items==NULL vec with
`[0,0)` (pedantic UB, VERIFY-018 finding F2), which its contract leaves
out until the function asks for the pointer itself. (Since VERIFY-429 the
program makes `malloc` fail, as `dynvec_cover.c` does, and two outcomes are
left, those that WP proves dead.)

Three Shape-B modules now confirm the pattern independently, across
all three attribution variants (cover-TU direct, driver-header,
cover-TU direct with facade views). The per-module attribution check
remains in the checklist for `deque` and `fold`, and MCDC-007's
forward note — as refined by MCDC-010 — governs their audit
expectations: the module's panic-surface routing (require_msg-only vs
handler-invoking) determines whether a *panic-branch* ceiling exists,
but infeasible and environmental outcomes can still produce a ceiling
on a require_msg-only module — do not assume a clean audit from
routing alone.

## Status

| Module   | Driver             | Layer      | WP status    | Cover TU (MC/DC)                    | Notes                          |
|----------|--------------------|------------|--------------|-------------------------------------|--------------------------------|
| option   | `option_verify.h`  | semantics/ | ✅ Verified 222/228 at CI #1373, since VERIFY-039 G14; 222/230 at CI #1365, after G11; 189/223 when enforced (VERIFY-014, CI #1067; report-only #1065) | ✅ `option_cover.c` — landed, 100% (32/32) since VERIFY-402, 96.7% (29/30) before, MCDC-006 (CI #1072) | First driver; pattern baseline confirmed; Shape B (confirmed) |
| result   | `result_verify.h`  | semantics/ | ✅ Verified 207/213 at CI #1373, since VERIFY-039 G14; 207/215 at CI #1365, after G11; 185/215 when enforced (VERIFY-015, CI #1090; report-only #1089) | ✅ `result_cover.c` — landed, 100% (28/28), MCDC-007 (CI #1089); attribution confirmed | Second driver; first union-typed module (union-model hypothesis, VERIFY-015); first clean Shape-B audit; Shape B (confirmed) |
| vec      | `vec_verify.h`     | data/      | ✅ Verified 5042/5133 since VERIFY-428 (mem_swap takes two regions of any size); 5018/5109 since VERIFY-413 (what a call that works leaves); 4903/4994 since VERIFY-407 (what a refused call leaves); 4695/4786 since VERIFY-400 (what a read-only view's five functions do, and three lengths); 4574/4665 since VERIFY-399 (checked.h's at i64 more, at isize fewer, checked_add's two proved); 5559/5652 since VERIFY-396 (what the comparisons say of the bytes, 38 goals, proved); 5521/5614 since VERIFY-390 (`mem_move`'s bytes, four goals, proved); 5517/5610 since VERIFY-376, 5505/5598 since VERIFY-173 (`error_message`'s case for `ERR_EMPTY`, two goals, proved); 5503/5596 at ba39dea and 12ee338, since VERIFY-062 (the pointer NULL exactly when the capacity is 0, eight goals, proved); 5495/5588 at afabc7d and db4509d, since VERIFY-059 (the results of ptr.h's two bounds checks, twelve goals, proved); 5483/5576 at a32639e and 6102084, since VERIFY-058 (ptr.h's and arena.h's `in_object` calls, eight goals, proved); 5475/5568 at CI #1380, since the VERIFY-008 overlap fix; 5481/5574 at CI #1375, since VERIFY-040 round 2; 5475/5569 at CI #1374, since VERIFY-040 round 1; 5474/5569 at CI #1373, since VERIFY-039 G18; 5466/5578 at CI #1365; earlier 5285/5473 — 5271/5467 before VERIFY-023 (VERIFY-018, enforced CI #1154; ratcheted CI #1187 Commit 9/9b, CI #1202 API-001, and CI #1247/43a46b1 for the F4 closure measured at CI #1246/c427548; baseline CI #1152; report-only #1150–#1151) | ✅ `vec_cover.c` — landed, 98.8% (158/160 since VERIFY-062, 155/158 before), MCDC-010 (CI #1146); attribution confirmed (third variant: direct instantiation, conditions on the cover TU) | Third driver; first data/-layer module; first Typed+Cast driver; STRUCTS/FUNCTIONS split (F3) landed first; new macro-body-loop residual class (g) forward-flagged for deque; F4 closed by contract at CI #1247 (198 → 196, fresh-result arm 22 → 20); Shape B (confirmed) |
| deque    | `deque_verify.h`   | data/      | ✅ Verified 1838/1850 since VERIFY-413 (what a call that works leaves); 1810/1822 since VERIFY-407 (what a refused call leaves); 1655/1667 since VERIFY-173 (`error_message`'s case for `ERR_EMPTY`, two goals, proved); 1653/1665 at CI #1374, since VERIFY-040 round 1; 1656/1673 at CI #1373, since VERIFY-039 G14; 1656/1675 at CI #1365, after G11; 1601/1668 when enforced (VERIFY-019, CI #1238; baseline #1234; name-stable #1237; re-confirmed #1239–#1240) | ✅ `deque_cover.c` — landed, 100% (82/82), MCDC-011 (CI #1234); attribution confirmed (third variant: direct instantiation) | Fourth driver; second data/-layer module; first data/-layer driver on plain Typed; STRUCTS/FUNCTIONS split (F3 checklist) landed first at CI #1225; **zero core-substrate inheritance** — first inherited surface smaller than its predecessor's; class (g) withdrawn (a ring shifts nothing); memory-model invariant (VERIFY-019-M); closed VERIFY-018 F4 by elimination — confirming fix landed in `vec_verify.h`, measured CI #1246 (c427548) and ratcheted CI #1247 (43a46b1), vec 198 → 196; Shape B (confirmed) |
| bitset   | `bitset_verify.h`  | data/      | ✅ Verified 4314/4387 since VERIFY-428 (mem_swap takes two regions of any size); 4290/4363 since VERIFY-422 (which bits and, or and xor leave); 4255/4327 since VERIFY-413 (what a call that works leaves); 4200/4272 since VERIFY-400 (what a read-only view's five functions do, three lengths, and what borrowed_str_eq compares); 4078/4150 since VERIFY-399 (checked.h's at i64 more, at isize fewer, checked_add's two proved); 5063/5137 since VERIFY-396 (what the comparisons say of the bytes, 38 goals, proved); 5025/5099 since VERIFY-390 (`mem_move`'s bytes, four goals, proved); 5021/5095 since VERIFY-386 (`bitset_or` clears the padding, twenty-three goals, proved); 4998/5072 since VERIFY-376 (`mem_copy`'s and `mem_swap`'s bytes, twelve goals, proved); 4986/5060 at afabc7d and db4509d, since VERIFY-059 (the results of ptr.h's two bounds checks, twelve goals, proved); 4974/5048 at a32639e and 6102084, since VERIFY-058 (ptr.h's two `in_object` calls, proved); 4972/5046 at CI #1380, since the VERIFY-008 overlap fix; 4978/5052 at CI #1375, since VERIFY-040 round 2; 4967/5043 at CI #1374, since VERIFY-040 round 1; 4963/5041 at CI #1373, since VERIFY-039 G18; 4953/5049 at CI #1365; earlier 4845/5008 — 4839/5002 before VERIFY-023; gate wired at CI #1285, see VERIFY-020 reading note (VERIFY-020, enforced CI #1260 at 158; ratcheted CI #1265 to 163 after F2/F5; re-confirmed CI #1266; report-only #1249–#1259) | — not a cover TU; `data/bitset.h` measured directly, 97.1% (134/138) since VERIFY-040 round 2, 97.0% (130/134) before, MCDC-012 | Fifth driver, third data/-layer module; **interposition driver, not Shape B** — contracts none of bitset's functions, exists only to supply a contracted `option_usize`; contracts live in `data/bitset.h` in place; 71 own residuals at CI #1266, the most of any driver-verified module, not the fewest (VERIFY-020's note of 2026-10-16); F4 specification-strength inheritance (new residual shape); E1/F5 both instances of a logically-redundant clause being load-bearing for the prover |
| hashmap  | `hashmap_verify.h` | data/      | ✅ Verified 3495/3535 since VERIFY-421 (as many as CI counted, and one inherited goal more that no prover finds here); 3509/3548 since VERIFY-414 (the order of the slots, and which element a call finds); 3917/3957 since VERIFY-400 (what a read-only view's five functions do, and three lengths); 3796/3836 since VERIFY-399 (checked.h's at i64 more, at isize fewer, checked_add's two proved); 4781/4823 since VERIFY-396 (what the comparisons say of the bytes, 20 goals, proved); 4761/4803 since VERIFY-356 (`insert` updates a key at the load limit); 4735/4777 at VERIFY-187 (each probe loop's frame counted at the entry; the four frame goals proved); 4731/4777 at VERIFY-176 (VERIFY-175's change, `insert`'s `is_new_key` removed, and the nine parts its dead branch split off, each proved); 4740/4786 at VERIFY-173 (`error_message`'s case for `ERR_EMPTY`, two goals, proved); 4738/4784 (VERIFY-056; runs 1–2 8152928 and 2bad3cd, enforced from run 3); 4585/4640 at VERIFY-055 | — (Shape A; `hashmap_impl.h` measured in place, 75/76 since VERIFY-414, 94/96 at VERIFY-356, 90/92 at VERIFY-175, 91/94 at MCDC-021) | Contracts in place, under `-CC`; a defect in `remove` at capacities 1 and 2, found after VERIFY-055's enforcement, repaired by VERIFY-056; since VERIFY-414 which element a call finds, from the order of the slots; the driver supplies contracted hash and equality functions at `u64 → int`, any hash; 1 own residual, a mask, which CBMC checks |
| map      | `map_verify.h`     | algo/      | ✅ landed, 113/117 (VERIFY-384) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` | Distinct in/out types          |
| filter   | `filter_verify.h`  | algo/      | ✅ landed, 144/146 (VERIFY-380) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| fold     | `fold_verify.h`    | algo/      | ✅ landed, 49/51 (VERIFY-384) | `fold_cover.c`, 14/14 (MCDC-023) | Infallible & fallible variants; Shape B (absent from MC/DC table) |
| find     | `find_verify.h`    | algo/      | ✅ landed, 152/159 (VERIFY-375) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| any_all  | `any_all_verify.h` | algo/      | ✅ landed, 96/100 (VERIFY-375) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| sort     | `sort_verify.h`    | algo/      | ✅ landed, 776/779 (VERIFY-428), with the order it leaves, and the elements, in its contract (VERIFY-388) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| search   | `search_verify.h`  | algo/      | ✅ landed, 278/281 (VERIFY-386); 276/279 until both answers were kept before either is stored (VERIFY-385) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| unique   | `unique_verify.h`  | algo/      | ✅ landed, 106/107 (VERIFY-380) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |
| reverse  | `reverse_verify.h` | algo/      | ✅ landed, 108/109 (VERIFY-428) | Generic: Shape A, via `_impl.h`; typed: `algo_typed_cover.c` |                                |

> **Correction (2026-10-16, VERIFY-039 batch 3 and G10).** The bitset row's
> "E1/F5 both instances of a logically-redundant clause being load-bearing
> for the prover" holds for E1 only. At `bitset_not`, F5's control, 61e1312
> widened the first precondition to admit `bs->words == \null` as well as
> deleting the clause, and the five goals F5 recorded as timeouts of a
> correct specification were a requirement the contracts omitted, that
> `*bs` be readable. G10 (ec56091) stated it, and they closed.

A module's row changes with its pin, in the same push: `8 · Records` compares
the two (`tools/doc_tables.py`, VERIFY-381). When a driver or a cover TU is
added, record the module's generated-vs-scaffolding attribution split per the
attribution-nuance note above. The single-file macro families, whose
dispositions are listed above, are not part of this table.
