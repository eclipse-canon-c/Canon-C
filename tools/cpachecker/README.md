# CPAchecker: tools/cbmc/'s harnesses under a second model checker

CBMC (`tools/cbmc/`) checks the functions of `core/` by bounded model
checking: it unrolls each loop to a bound and decides each claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses, and shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. `19 · CPAchecker`
runs it on the harnesses CBMC checks, unchanged (VERIFY-229 to VERIFY-247).

| unit | header | path | job |
|------|--------|------|-----|
| `tools/cbmc/bits.c` | `core/primitives/bits.h`, eighteen functions | `fallback`: `-DCANON_BITS_FORCE_FALLBACK`, the portable code WP proves; `builtins`: GCC's `__builtin_popcountll`, `_clzll`, `_ctzll` and `_bswap16` to `_bswap64` | `cpachecker-bits`: `fallback` held; `builtins` held (VERIFY-236), but seven set aside |
| `tools/cbmc/checked.c` | `core/primitives/checked.h`, thirty-five functions | `fallback`: `-DCANON_CHECKED_FORCE_FALLBACK`, the portable code WP proves; `builtins`: GCC's `__builtin_add_overflow`, `_sub_overflow` and `_mul_overflow` | `cpachecker-checked`: `fallback` held (VERIFY-232), but four undecided; `builtins` held (VERIFY-236), but five undecided |
| `tools/cbmc/compare.c` | `core/primitives/compare.h`, twenty-four functions | `portable`: its one path, no builtin | `cpachecker-compare`, held (VERIFY-234) |
| `tools/cbmc/ptr.c` | `core/primitives/ptr.h`, twenty-one functions | `portable`: its one path | `cpachecker-ptr`, held (VERIFY-241) |
| `tools/cbmc/contract.c` | `core/primitives/contract.h`, three functions | `hosted`; `freestanding`: `-DCANON_FREESTANDING`, without `contract_default_handler` or its harness | `cpachecker-contract`, held (VERIFY-241), but three overflow runs left out |
| `tools/cbmc/lifetime.c` | `core/primitives/lifetime.h`, one function | `c11`: C11's atomics, `-std=c11`; `gnu`: GCC's `__atomic_fetch_add`; `plain`: `-DCANON_LIFETIME_NO_ATOMICS`; each `-DCANON_LIFETIME_DEBUG`. Its counter, a static, starts at its initializer, 1, where CBMC's `--nondet-static` starts it anywhere | `cpachecker-lifetime`: `plain` held (VERIFY-241), its control too since VERIFY-384; `c11` and `gnu` measured (VERIFY-240), where CPAchecker stops with an exception |
| `tools/cbmc/memory.c` | `core/memory.h` | `hosted`; CBMC's `--malloc-may-fail` has no counterpart here | `cpachecker-memory`, measured (VERIFY-242); its source read since `shim.h` declares CBMC's own primitives (VERIFY-243); measured under predicate analysis too (VERIFY-244), in a job of its own (VERIFY-245); held there, but what reached 900 s left out and five set aside, and its signed-overflow check held (VERIFY-247) |
| `tools/cbmc/arena.c` | `core/arena.h` | `release`; `debug`: `-DCANON_ARENA_DEBUG -DCANON_LIFETIME_DEBUG`; `debug_plain`: those and `-DCANON_LIFETIME_NO_ATOMICS`, a path CBMC does not take (VERIFY-243) | `cpachecker-arena`: `release` and `debug_plain` held (VERIFY-243, VERIFY-244), but six undecided on each; `debug` measured (VERIFY-242) |
| `tools/cbmc/pool.c` | `core/pool.h` | `release`; `debug` and `debug_plain`, as `arena.c`'s | `cpachecker-pool`: `release` and `debug_plain` held (VERIFY-243, VERIFY-244), but four undecided on each; `debug` measured (VERIFY-242) |
| `tools/cbmc/region.c` | `core/region.h` | `default`; `ndebug`; `strict`: `-DNDEBUG -DCANON_STRICT`; `no_parent`; `debug` and `debug_plain`, as `arena.c`'s | `cpachecker-region`, a job per path (VERIFY-245): its claims check measured (VERIFY-242, VERIFY-243), held but on `debug` (VERIFY-247), what reached 900 s, or a TRUE past 600 s, left out; its overflow check held but on `debug` (VERIFY-245); its `any_hook` chooses a hook with `if`s (VERIFY-244) |
| `tools/cbmc/slice.c` | `core/slice.h` | `default`; `ndebug`; `odd`: `-DSLICE_ELEM_ODD` | `cpachecker-slice`, measured (VERIFY-242); and under predicate analysis too (VERIFY-244), a job per path (VERIFY-245); held there, but what reached 900 s left out and two set aside on `default` and `ndebug`, and its signed-overflow check held (VERIFY-247) |
| `tools/cbmc/ownership.c` | `core/ownership.h` | `default`; `no_require`: `-DCANON_NO_REQUIRE` | `cpachecker-ownership`, measured (VERIFY-242), its source read since `harness_owned_elem_drop` chooses its free function with an `if` (VERIFY-243); held (VERIFY-244) |
| `tools/cbmc/algo.c` | `algo/`'s eight `*_impl.h` | `default` | `cpachecker-algo`, measured (VERIFY-371), its source read since VERIFY-372: 13 of its 21 harnesses UNKNOWN there, an incomplete analysis, and 8 stopped by an exception in its solver's library; the overflow check held, all 21 TRUE (VERIFY-373) |
| `tools/cbmc/algo_typed.c` | the nineteen functions `algo/`'s macros make, at `int` | `default` | `cpachecker-algo`, the claims measured (VERIFY-375), the overflow check held (VERIFY-377) |
| `tools/cbmc/crc.c`, `file.c`, `intern.c`, `parse.c`, `random.c`, `stopwatch.c`, `str.c`, `str_join.c`, `str_split.c`, `str_view.c` | `util/`'s headers that have functions, but `log/log.h`, at whose list of arguments CPAchecker stops with an exception of its own | `default` | `cpachecker-util`: the overflow check held, but for eight harnesses it leaves UNKNOWN or stops at, and `parse.c`'s claims held (VERIFY-394); `random.c`'s and `stopwatch.c`'s claims held but for five that reach 900 s or the unit's budget, since a harness's generator and its copy have a declaration each, which it read as if the copy came first (VERIFY-398); the others' claims it leaves UNKNOWN, nearly all, and they are not run (VERIFY-391) |
| `tools/cbmc/saturating.c` | `core/primitives/saturating.h`, thirty functions | `portable`: its one path | `cpachecker-more`, measured (VERIFY-434), held but for five products, of which it checks three for overflow alone (VERIFY-437) |
| `tools/cbmc/option.c`, `result.c`, `borrow.c`; `array.c`, `bitset.c`, `vec.c`, `vec_slice.c`, `vec_fmt.c`, `hashmap.c`, `priority_queue.c`, `pq_typed.c` | the functions of `semantics/` and `data/` that CBMC checks beside WP | CBMC's; `bitset.c` on `bits.h`'s own code, for of what GCC's builtins give CPAchecker is wrong (VERIFY-235) | `cpachecker-more`, measured (VERIFY-434); held since VERIFY-437: the claims of `option.c`, `result.c`, `array.c`, `hashmap.c` and `priority_queue.c`, `array.c`'s equal set aside, and the overflow check of these and the others but `vec.c`, which CPAchecker could not read then; those others' claims, and `vec.c`'s, measured under predicate analysis |

A path runs the harnesses and the control its preprocessed source
defines, and the notice names those it leaves out (VERIFY-240). An entry
that uses a primitive of CBMC's own `shim.h` does not map, in its body
or a function of its unit it reaches, is not run, and the notice names
it: `memory.c`'s `harness_mem_alloc`, `harness_mem_free` and
`harness_mem_alloc_array_checked`, whose claims ask CBMC for an object's
size, an offset, the same object or a leak (VERIFY-242). A step given
`--budget MINUTES` starts no run past it, and the notice names those not
run; the allocators' steps have 75 and 20 minutes, within step limits of
100 and 40 (VERIFY-242); a held run the budget skips fails the step, and
`arena.c`'s and `pool.c`'s held `release` paths run first (VERIFY-243).
Every path's controls run before any path's harnesses, so that a budget
spent skips no control (VERIFY-244, VERIFY-245). `--path P` runs one
path of a unit: `region.c`'s six and the predicate analysis's four run
in jobs of their own, each with 180 minutes within a step limit of 210,
where one budget for a unit's paths reached only its first (VERIFY-244;
VERIFY-245, the author's choice); held since VERIFY-247, each with 60
minutes within a step limit of 100. A claim of a control may be in a
function of its unit the control names, as `ptr.c`'s is in
`contract_fails`, the contract handler it sets.

**Debug without atomics.** `arena.c`'s, `pool.c`'s and `region.c`'s
`debug` paths take `lifetime.h`'s counter on GCC's `__atomic_fetch_add`,
where CPAchecker 4.3 stops building its model of the program
(VERIFY-241, VERIFY-242). `debug_plain` is each of them with
`-DCANON_LIFETIME_NO_ATOMICS`, the counter's plain level, as
`lifetime.c`'s `plain` path, so that CPAchecker reaches the debug code:
a path CBMC does not take, which differs from `debug` in that counter
alone, whose plain level CBMC checks on `lifetime.c` (VERIFY-243, the
author's choice). `debug` stays measured; `arena.c`'s and `pool.c`'s
`debug_plain` are held as their `release` is (VERIFY-244).

**Another analysis.** CPAchecker's default configuration selects an
analysis by what a program holds, and for `slice.c` and `memory.c` it
selects a value analysis with fallbacks, which takes the object `malloc`
gives for an unknown value: there `slice.c`'s control is TRUE, a
counterexample CBMC finds missed, and `memory.c`'s UNKNOWN (VERIFY-243).
`cpachecker.py run --analysis predicate` runs a unit `ANALYZED` names
under CPAchecker's predicate analysis, `--predicateAnalysis`, which the
signed-overflow check runs too and which models `malloc`'s objects:
`slice.c` and `memory.c`, measured, beside the default, their notices
titled ", predicate analysis" (VERIFY-244, the author's choice), the
comma escaped, which GitHub otherwise reads as the title's end
(VERIFY-245). There `slice.c`'s control is FALSE at its claim
(VERIFY-244); `memory.c`'s stays UNKNOWN until the analysis is told to
handle `memcpy`, as its own error says,
`cpa.predicate.enableMemoryAssignmentFunctions=true`, which it is since
VERIFY-245, the author's choice. Both are held there since VERIFY-247,
the author's choice, after two runs on the same input gave the same
verdicts: `ANALYZED_HELD` names the unit, `UNDECIDED_UNDER` the harnesses
not run there, those that reached 900 s and the few left UNKNOWN or
without a verdict sooner, and `SET_ASIDE_UNDER` those set aside, each
held FALSE at its claim, CPAchecker's false reports where CBMC verifies
the claim: `slice.c`'s `harness_slice_elem_get` and
`harness_slice_elem_get_unchecked` on `default` and `ndebug`, and
`memory.c`'s `harness_mem_copy`, `harness_mem_move`, `harness_mem_swap`,
`harness_mem_swap_buf` and `harness_mem_move_bytes`.

**K-induction** unwinds a program as far as its loops turn, as CBMC does. It
was measured once, with 300 s of CPU a run, on `algo/`, on seven of `util/`'s
units and on those of `semantics/` and `data/` (VERIFY-434). Where it refuted
the unit's control it decided what the default had, and two claims of `str.h`
more; it called five claims of `util/` false that CBMC verifies; and it found
four controls true (below). Of `algo/`'s forty claims it decided none, and the
predicate analysis, measured there too, none either. Neither is asked there
again (VERIFY-437).

**A control that CPAchecker finds true** says that its TRUE means nothing
there: a false claim passes too. K-induction found `option.c`'s, `result.c`'s,
`borrow.c`'s and `intern.c`'s so, and the default `borrow.c`'s, whose objects
come from `malloc`, as `slice.c`'s do (above). What a control does not refute is
not held. Of `borrow.c` the predicate analysis is asked, and of `bitset.c`,
`vec.c`, `vec_slice.c`, `vec_fmt.c` and `pq_typed.c`, of whose claims the default
decides none (VERIFY-437).

**Not taken**: `hashmap_typed.c` and `pq_order.c`, whose hash and order are
any function at all, which CBMC has a word for and SV-COMP has none;
`dynvec.c`, `smallvec.c` and `dynstring.c`, most of whose claims ask for the
size of an object; and `log.c`.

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
and `nondet_f32` and `nondet_f64` `_float` and `_double`; `nondet_bool`
and `nondet_int`, `ptr.c`'s and `contract.c`'s, are `_bool` and `_int`
(VERIFY-240), and `nondet_unsigned`, `region.c`'s, `_uint` (VERIFY-242);
`__CPROVER_r_ok(p, n)`, in `arena.c`'s one assumption, that a buffer it
allocated is readable, is `1`, which an object `malloc` gives is
(VERIFY-242); CBMC's own tests of NaN, `__CPROVER_isnanf` and
`__CPROVER_isnand`, are glibc's `__isnanf` and `__isnan`, the tool's
test of NaN, not `x != x`, the one `compare.h`'s comparators make
(VERIFY-233). Those are the idioms the units taken use, but
`contract.c`'s `nondet_handler`, which returns a handler and has no
SV-COMP name, and CBMC's own pointer primitives, which `memory.c`'s
claims use, as above, declared with their types at LP64 so that
CPAchecker reads a source that names them, which it refuses while they
are undeclared (VERIFY-243); a unit that uses others gets theirs when it
is taken. CBMC, given the shimmed source, finds what it finds in `bits.c`
(VERIFY-229), in `checked.c`'s fallback (VERIFY-231) and in `compare.c`
(VERIFY-233), property for property, and on the allocators' fifteen
paths verifies each harness and refutes each control at its claim
(VERIFY-242), and so with the declarations, on `ownership.c` as changed
and on the three `debug_plain` paths (VERIFY-243).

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
the author's choice), and `harness_pool_reset_secure` on `debug_plain`,
1800 s, having used 398.3 to 897.9 s in 19 runs and reached 900 in the
next (VERIFY-378); and, since VERIFY-385 changed their units, 1800 s each,
`harness_region_attach_arena` on `ndebug` and `no_parent`,
`harness_region_register` on `strict` and `harness_pool_reset_secure` on
`release`, which used 674.0 to 1000.2 s in its run. Three others of
`region.h`'s reached 1800 s there and are not run (VERIFY-386). The last of
the four has 3000 s, having used 909.7 s in one run and 1633.9 in the next
(VERIFY-387). Its verdict is CPAchecker's
"Verification result":
TRUE, no failed claim reachable; FALSE, one is; UNKNOWN, undecided; or
none, CPAchecker having stopped without one. Each run's CPU time,
CPAchecker's and its children's, is reported beside its wall time
(VERIFY-231). Each harness must be TRUE, and each set aside and the
control FALSE at its claim, or the run fails. A notice for each path, "cpachecker
bits.h fallback: N of N held harnesses TRUE; measured, not held: ...; the
control FALSE at its claim; the slowest NAME, N s, N s of CPU; M
minutes", and one naming CPAchecker's version and Java's.

**Where a FALSE falls.** `shim.h` passes each `__CPROVER_assert`'s
description to `__assert_fail`, and CPAchecker names it where it finds
the claim failed: "Condition "..." failed". A FALSE is reported at its
claim, one of its entry function's, and at each other condition
CPAchecker names with it, or at those others, not its claim; each
verdict's line is shown whole (VERIFY-236). A control, and a harness set
aside, must be FALSE at its claim (VERIFY-237). `checked.h`'s control is
FALSE at its claim and, named first, at `checked.h`'s own assertion in
`checked_add_u8`, "(result) != (void*)0", which no path from it fails: a
false report beside the right one. Until VERIFY-236 each line was cut at
160 characters, within that first condition, and VERIFY-235 read it as
the only one named.

**Signed overflow.** `cpachecker.py overflow` runs each harness of each
path, but those `UNDECIDED` names, under CPAchecker's own signed-overflow
analysis, `--predicateAnalysis--overflow` with its configuration's
specification: the check CBMC makes with `--signed-overflow-check`.
Beside them, a control it appends to each preprocessed source,
`cpachecker_overflow_control`, whose `a + 1` overflows where `a` is
`INT_MAX`. Measured (VERIFY-238), it is held (VERIFY-239, the author's
choice): each harness must be TRUE, and the control FALSE at its line,
"integer overflow in line N" where N is its `a + 1`'s, or the job fails.
A notice for each path, "cpachecker bits.h fallback, signed overflow: N
of N held harnesses TRUE; the control FALSE at its line; the slowest
NAME, N s, N s of CPU; M minutes". The workflow runs it after each job's
check, within 30 minutes.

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
`builtins` paths, measured (VERIFY-235), are held since VERIFY-236; a
unit's entry may name the record that measures a path of it.
`arena.c`'s and `pool.c`'s `release` paths, measured (VERIFY-242), are
held since VERIFY-243, and their `debug_plain` paths, measured
(VERIFY-243), since VERIFY-244. `ownership.c`, measured (VERIFY-242,
VERIFY-243), is held since VERIFY-244. `region.c`'s signed-overflow
check is held on its five paths without atomics since VERIFY-245, and
its claims check since VERIFY-247. `slice.c`'s and `memory.c`'s
signed-overflow checks are held since VERIFY-247, every harness TRUE in
every run, their claims under the default configuration measured, which
finds `slice.c`'s control TRUE and `memory.c`'s UNKNOWN: `OVERFLOW_HELD`.

**Undecided, not run.** `cpachecker.py`'s `UNDECIDED` names a harness
CPAchecker left UNKNOWN, at its 900 s or as an incomplete analysis, with
the record that measured it; it is not run, and the path's notice names
it, as `cbmc.py`'s undecided runs are (VERIFY-232, the author's choice):
`checked.c`'s `harness_checked_mul`, `harness_checked_mul_u64` and
`harness_checked_mul_isize`, the 64-bit multiplications checked against
a 128-bit product, the three CBMC leaves undecided too (VERIFY-215,
VERIFY-231); and on GCC's builtins those three and
`harness_checked_mul_u32`, through `__builtin_mul_overflow`, UNKNOWN
there at 900 s (VERIFY-235), of which CBMC leaves
`harness_checked_mul_isize` undecided (VERIFY-236, the author's choice);
and `harness_checked_mul_i64` on both paths, the same product as `isize`'s
where CPAchecker runs, and undecided by CBMC too (VERIFY-399).
On `release`, `arena.c`'s `harness_arena_alloc_zero` and
`harness_arena_alloc_aligned_zero` and `pool.c`'s
`harness_pool_get_const`, "incomplete analysis" within 8 s in both
checks (VERIFY-242; VERIFY-243, the author's choice). `CLAIMS_UNDECIDED`
names a harness only the claims check leaves out, UNKNOWN there and TRUE
under the signed-overflow analysis, which still runs it: on `release`,
`arena.c`'s four other allocations, "incomplete analysis" within 11 s,
and `pool.c`'s `harness_pool_init`, UNKNOWN at its 900 s, and its two
allocations of zero bytes, within 5 s (VERIFY-242; VERIFY-243, the
author's choice). On `debug_plain`, the same harnesses, as VERIFY-243
measured them there, in the same tables (VERIFY-244, the author's
choice). On `region.c`'s five paths without atomics, the harnesses two
runs on the same input left UNKNOWN at 900 s, and
`harness_region_register` on `ndebug` and `debug_plain`, TRUE past 600 s
of CPU in one, CPU times moving between 0.60 and 1.38 times from run to
run (VERIFY-245, VERIFY-246; VERIFY-247, the author's choice).

**Left out of the overflow check, and controls left out.**
`OVERFLOW_UNDECIDED` names a harness the signed-overflow analysis does not
run, with the record that measured it UNKNOWN there: `contract.c`'s
`harness_contract_default_handler` and `harness_contract_fail_` on
`hosted`, and `harness_contract_fail_` on `freestanding`, "incomplete
analysis" in about 2 s (VERIFY-240). `CONTROLS_OUT` names a control a
path cannot refute here, not run, its notice "the control left out". It
names none since VERIFY-384. Until then it had `lifetime.c`'s on `plain`,
whose claim was false for a counter CBMC's `--nondet-static` gives and held
from the counter's initializer, 1, where CPAchecker starts it (VERIFY-241,
the author's choice). A run without a verdict shows the first line that says why,
CPAchecker's "Error: ..." or a Java exception's (VERIFY-241), and for an
exception its first two frames, CPAchecker's own first frame and the
first exception it says caused it; a control not refuted where it should
be shows CPAchecker's warnings, its log's lines of level WARNING or
SEVERE, eight at most (VERIFY-243).

**Set aside.** `cpachecker.py`'s `SET_ASIDE` names a harness CPAchecker
reports FALSE where CBMC verifies it, its false report, with the record
that measured it. It is run and set aside strictly, as `cbmc.py`'s
`SET_ASIDE` properties are (VERIFY-217): it must be FALSE at its claim,
and TRUE, or no verdict, fails the run, the entry stale (VERIFY-236, the
author's choice; at its claim, VERIFY-237). `bits.c`'s seven on GCC's builtins that reach `__builtin_clzll`,
`__builtin_ctzll` or `__builtin_bswap16` to `__builtin_bswap64`:
`harness_bits_clz`, `harness_bits_ctz`, `harness_bits_ffs`,
`harness_bits_fls`, `harness_bits_bswap16`, `harness_bits_bswap32` and
`harness_bits_bswap64`, each FALSE at its claim of what the builtin
returns (VERIFY-235), which CBMC verifies there (VERIFY-214);
`harness_bits_popcount`, through `__builtin_popcountll`, is TRUE.
`cpachecker.py check`, in `8 · Records`, holds each entry of `MEASURED`,
`UNDECIDED`, `CLAIMS_UNDECIDED`, `SET_ASIDE`, `OVERFLOW_UNDECIDED` and
`LIMITS` to a path and a harness of its unit, each entry of `ANALYZED` to
a unit and an analysis and each of `OVERFLOW_HELD` to a unit and a path,
and each record to naming what it measures.

    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/checked.c --tool DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/compare.c --tool DIR
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/slice.c --tool DIR --analysis predicate
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/region.c --tool DIR --path default --budget 180
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bitset.c --tool DIR --analysis predicate --limit 300
    python3 tools/cpachecker/cpachecker.py check

`run` writes each unit's preprocessed source and each harness's output to
`cpachecker_out/`, run from the repository's root; `--report-only` makes
it hold nothing, as run 1 did. Nothing of CPAchecker is run outside CI.

**Trusted**: CPAchecker 4.3 and its SMT solvers, the Java runtime, the
preprocessor (`gcc -E`), and the archive, held to its pinned SHA-256.
