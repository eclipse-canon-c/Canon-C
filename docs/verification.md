# Verification

What is proved of Canon-C and with what, what else checks it, and where each of
them stops. CI runs the proofs on every push to master that can change them.

This page says what holds today. Its tables between two `trace.py` comments are
made by `tools/trace/trace.py` from the places where CI holds each figure, and
`8 · Records` compares them with the page on every push (VERIFY-430). Each change
has its record in [`deviations.md`](deviations.md), and [`history.md`](history.md)
has a line for each. [`traceability.md`](traceability.md) has one row for each
header, with its tests and its coverage, and every argument for a goal that is
left.

## In all

<!-- trace.py: card -->

| what | how much |
|:--|:--|
| headers proved in units of their own | **27**, of `core/`, `semantics/` and `data/`, with 534 functions; `lifetime.h` in one configuration of four |
| goals of these units | 65063: **64424 proved (99.02%)**, 639 left, each with its name and its argument |
| goals of the families | 21662 in 42 families of `7`: 21427 proved (98.92%), 235 left. They prove 129 functions more: `algo/`'s, `util/`'s and those that `data/`'s macros make |
| of the units' goals, those that one prover alone proves | 283, and 925 that two of the three do (`13`) |
| proved in Coq | 47 goals that the provers leave (`12`), counted as left above: 19 of `bits.h`, 8 of `ptr.h`, 2 of `memory.h`, 14 of `bitset.h`, 1 of the hash map, 2 of `random.h` and 1 of `crc.h`, the units' again in each unit that includes them; and 5 that only the Cortex-M4 or the MSP430 leaves |
| functions that CBMC checks | 546, by 42 files of harnesses (`18`) |
| and CPAchecker | the claims of 249 of them, and no signed overflow in 426 (`19`) |

<!-- trace.py: end -->

"Proved" means proved by Frama-C's WP, for every input that a contract admits, in
the configuration that the next section sets out, at the type sizes of x86-64;
`core/` at eleven other models too, and the rest at one or two ("Machine models",
below). No goal is left that is known to be false, but those that three families have
on purpose, to show that WP does not prove what is not so.

Where to read on:

- **the configuration**: the tools and what is trusted, what "no run-time error"
  covers, what the preprocessor gives the proofs, and what each other check is
  evidence for;
- **the headers, one by one**: what each header's contracts say, what they do not,
  and what is left;
- **the families of `7`**: `algo/`, `util/`, and the contracts in macros' bodies.

---

## The proved configuration

Every claim on this page, "verified", "proved", "no run-time error", is
about the code Frama-C sees: each unit's file as its job preprocesses it,
analysed by the tools below. This section states that configuration, and
where it differs from the builds that ship. A change to a job's flags, to a
`__FRAMAC__` branch or to the toolchain's pins changes it.

### The tools, and what is trusted

- **Pinned** in `.github/actions/framac-setup` and overridden by no job:
  Frama-C 29.0 with WP, Alt-Ergo 2.6.3, Z3 4.15.2 and CVC5 1.2.1 through
  Why3 1.7.2, on OCaml 4.14.2. `docs/frama-c.md` sets it beside the
  current release, 33.0, and audits the plugins CI runs, what each leaves
  out, those it does not run, and the dispositions that no longer held
  (VERIFY-255 to VERIFY-258).
- **Every proof job** of `4`, `5` and `6` runs `-wp -wp-rte -wp-split
  -wp-prover alt-ergo,z3,cvc5 -wp-timeout 120` on every function of its unit
  (none sets `-wp-fct`), with the memory model Typed (checked, saturating,
  bits, lifetime, error, option, result, deque, range) or Typed+Cast (the other
  units). `7`'s families run the same, two of them with 300 s a goal, and those
  that prove what no other job does on their own functions alone (`-wp-fct`).
  `frama-c-diag`
  adds `-variadic-no-translation`, without which diag.h's stdio declarations do
  not bind. A goal counts as proved if WP's simplifier, Qed, closes it or one
  prover proves it. `13 · Prover agreement` runs each unit once with each prover
  alone, on every push that can change it, and fails when a unit's unproved goals
  are not its job's, or when the goals that one or two provers prove are not its
  pins (`tools/agreement/`). A proof that takes a prover over 30 s is left out of
  that comparison, for on another run it can pass the limit.
- **52 goals are proved in Coq**: 19 of `bits.h` (VERIFY-061, VERIFY-455), 10 of `ptr.h`
  and `memory.h` (VERIFY-440), and 23 of the bitset (VERIFY-444, VERIFY-455), the hash map,
  `random.h`, `crc.h` and three functions of `algo/` (VERIFY-444). They say what a
  mask, a shift or a cast leaves of a number; which bits a search has passed, and how
  many are set; what an induction over a set's bits gives; and, four of them, that the
  bytes that were copied are the element's. By Coq 8.18.0 with Why3's Coq library,
  why3-coq 1.7.2. `12 · Coq` compiles each proof and has WP accept it for its goal: those
  of the three headers of `core/` at x86_64 and the nine machine models below, the others
  at x86_64, the Cortex-M4 or the MSP430, where a job leaves them. Coq's kernel checks
  every step of those proofs. What they prove, though, is the goal as WP generated it and
  Why3 printed it for Coq, and they rest on WP's axioms for its integers, its bit
  operations and its memory, which `tools/coq/`'s three tools check are declared in the
  scripts themselves.
- **CBMC checks functions by another method**, those that WP proves among them
  (`18 · CBMC`, `tools/cbmc/`): CBMC 5.95.1, Ubuntu 24.04's. It takes a function
  with every input that a harness gives it, bit by bit, and asks whether what the
  function is said to do holds: a specification written in `tools/cbmc/`, apart
  from the contract and from the code. It asks for undefined behaviour too: an
  access outside an object, a pointer that is none, a signed overflow, a shift too
  far, a division by zero. Every function of `core/`, but one loop that only
  Visual C++ builds; of `algo/`, of `util/`, of `data/hashmap/` and of
  `data/convenience/`; and in the rest of `semantics/` and `data/` each one in which
  WP leaves a goal of its own, and some more. What a harness gives and asks is said
  with each header below. It shares no code with Frama-C, Why3 or the provers. It
  trusts CBMC and its solver, MiniSat 2.2.1; Z3 4.8.12 (Ubuntu's) for the runs that
  `cbmc.py`'s `SOLVERS` names; its models of GCC's builtins, of pointers and of calls
  through them, of the C library's functions and of the atomic operations; the
  harnesses' stand-ins for `abort()` and `__builtin_trap()`; and the runner's
  `gcc -E`.
- **CPAchecker 4.3 reads the same harnesses** (`19 · CPAchecker`,
  `tools/cpachecker/`), and decides by other methods: k-induction, interpolation,
  predicate abstraction and value analysis side by side. It holds the claims of most of
  `core/`'s and some of `util/`'s, and that no signed sum passes its type in nearly all
  of both and in `algo/`'s. "CBMC and CPAchecker, side by side", below, has every run of
  `core/`. It trusts CPAchecker and its solvers, the Java runtime, the preprocessor, and
  the archive from its Zenodo record, held to its SHA-256.
- **Trusted, not proved:**
  - the Frama-C kernel, its RTE and Variadic plugins, and WP's generation of
    the goals and its memory models;
  - Why3 and its prover drivers, and the three provers. Why3 1.7.2 registers
    the pinned Alt-Ergo and Z3 with a "version not recognized" warning, and
    CVC5 is registered by hand (`action.yml` says why);
  - the preprocessor: Frama-C runs `gcc -E` on the runner, with its own libc
    headers in place of the system's (`-nostdinc`);
  - Frama-C's specifications of the C library functions the units call,
    `memcpy`, `memmove`, `memset`, `memcmp`, `strlen`, `malloc` and `free`
    among them;
  - three declarations the project adds for Frama-C only: the trusted
    axioms of diag.h's `snprintf` and `fprintf` (VERIFY-017) and
    stringbuf.h's `vsnprintf` (VERIFY-031), which merges with Frama-C's own
    specification of it;
  - what the proofs say of a function the caller gives, in declarations for
    Frama-C only: that it writes nothing, or its result alone (`compare.h`,
    `map_impl.h`, `fold.h`, and the drivers of `algo/`, of the priority queue and
    of the hash map). Three things more are axioms: that a mapping's result is
    made of its element's bytes and of the context pointer (`map_impl.h`,
    VERIFY-383); that a comparator's answer is made of the two elements' bytes
    and of the context pointer; and that one which puts an element after another
    does not put the other after the one (`compare.h`: for the sorts since
    VERIFY-388, for the priority queue since VERIFY-427). A function that does
    otherwise, one that counts its own calls say, is outside these proofs;
  - definitions that are written as axioms, for WP reads them so: what a value is
    for none and for one more. How many elements are equal to one, how many slots
    of a map are in use, a CRC's register, a string's hash, the length of strings
    that are joined. What takes an induction about them is an axiom too where it
    is used, and proved by a loop in a family of `7` that does not use it:
    `counted`, `hashmap_facts`, `intern_alike`, `pq_facts`.

None of these tools is itself formally verified. No proof checks Frama-C,
WP, Why3 or the provers against a semantics of C or of logic. Coq's kernel,
which checks VERIFY-061's proofs step by step, is small and widely reviewed,
but it is trusted too. The tools are mature and used in industrial work, and
soundness bugs, which let a false goal be proved, have still been found in
SMT solvers over the years. What the project adds on its own side:
- three provers, so that a goal one of them cannot prove another often can.
  Since one prover suffices, they guard against a prover that proves a false
  goal only where they agree, and not against a fault they share, in WP's
  goals or Why3's translation. How many goals rest on one prover is in the table at
  the top. Those that Qed closes, most of them, rest on WP alone;
- pins on every proof job, which fail when a proved or unproved goal
  changes without a record;
- probes that test what the tools do, and found real gaps: the pointer
  probe (VERIFY-057) and Eva's runs in VERIFY-039's G13 and G17;
- every unproved goal named, with its argument, in `docs/deviations.md`;
- tests, sanitizers, fuzzing, coverage and builds by other compilers, CompCert
  among them (see "The other builds"), none of which shares the provers'
  code.

So "proved" on this page means: proved by Frama-C 29's WP with Alt-Ergo,
Z3 and CVC5 (and, for 52 goals, Coq), in the configuration
of this section, with the tools above trusted.

It is said of the C source. A compiler, an assembler and a linker come after
it. No proof here covers them, and what stands for them is that the tests are
built and run with many. One of those compilers is itself proved, CompCert, from
C to the assembly it prints; what would check the last step, a program's
executable against that assembly, is Valex, for a program and not for a
library of headers (`docs/for-future.md`).

### What "no run-time error" covers

`-wp-rte` adds a goal at each operation its options name. The jobs set none
of the kernel's `-warn-*` or `-rte-*` options, so Frama-C's defaults apply.
The lists below are those defaults as `frama-c -kernel-h` and `-rte-h` print
them; they were read from Frama-C 25, and the jobs run 29.0.

**Checked:**
- memory accesses through pointers and arrays;
- division and modulo by zero;
- signed overflow;
- shifts by a negative or too wide amount, and left shifts of negative values;
- conversions from floating point to integer;
- calls through function pointers;
- reads of `_Bool` objects holding other values;
- non-finite floating-point results;
- conversions of a pointer to an integer type too narrow for it.

A goal added is not a goal proved: the goal at a call through a function
pointer states `\valid_function`, which WP 29 does not implement, and those
goals are filed as residuals.

**Not checked**, among the behaviours C leaves undefined:
- **Pointer values** computed or read outside their object (6.5.6p8) or
  after it ends (6.2.4p2). Only `-warn-invalid-pointer` checks them, and no
  proof job sets it. The pointer probe of VERIFY-057, an experiment and not
  a gate, sets it for 26 of the main proof jobs' 28 units, all but
  compare.h's order and saturating.h, whose unit came after it (VERIFY-316), and not for the -CC families or the machine-model
  jobs, when its script, `probes.yml`, the
  toolchain setup, ptr.h, vec, deque, stack.h or the drivers change.
  VERIFY-058 repaired the false goals its first run found in ptr.h's three
  offsets, in twelve units. VERIFY-062's phase A closed the 19 reads of a
  container's own pointer: vec's and deque's pointer is NULL exactly when
  the capacity is 0. Its phase B closed 4 queries' reads: the queue's byte
  views require `pq_wf` or no buffer, and stringbuf's and region's queries
  require their stored pointer to point to an object that still exists.
  VERIFY-063 closed borrow's handles the same way, and kept the callers'
  contexts, which a caller may set to any value, with their argument. At
  `9 · Probes` #11, 1037 of its 1073 goals were proved; the 36 others are 14
  names, each kept with its argument.
- **Relational comparison and subtraction of pointers into different
  objects** (6.5.8p5, 6.5.6p9): no goal checks them. Until VERIFY-059,
  ptr.h's `ptr_in_range` and `ptr_range_in_range` documented that their
  pointers must be in one allocation and their contracts did not state it,
  so the proofs admitted calls that compared pointers into different
  objects, and in the second subtracted them. They now compare `uintptr_t`
  addresses, as `mem_regions_overlap` has since 6fb8442, so their results
  are implementation-defined (6.3.2.3p6), not undefined.
- **Reads of uninitialised objects**: `-rte-initialized` is off unless a
  function is named to it. Some reads are covered by the C library's
  specifications: Frama-C's `memcmp` requires both ranges initialised.
- **Unsequenced side effects** (6.5p2): `-unspecified-access` is off.
- **Concurrency.** WP models none. `docs/thread-safety.md` states the
  library's concurrency contract, and no proof covers it. One part, the
  generation of lifetime tokens, is tested by `lifetime-token-concurrency`:
  no duplicate token at atomic levels 1 and 2, no ThreadSanitizer race at
  level 2, and the race reported at level 4, its positive control.

Not undefined, and not checked: unsigned wraparound, defined by C;
conversions to an unsigned type, which reduce modulo 2^N (6.3.1.3p2);
conversions out of range to a signed type, and right shifts of negative
values, which are implementation-defined (6.3.1.3p3, 6.5.7p5).

### What the preprocessor gives Frama-C

**`-DCANON_NO_REQUIRE -DNDEBUG`, in every job.** `require`, `require_msg`,
`ensure` and `ensure_msg` expand to `((void)0)`, and so does checked.h's
`CHECKED_ASSERT_RESULT`. The checks are not part of what is proved. The
ACSL contracts state the conditions the proofs assume, not always in the
form the checks test: `mem_copy`'s check tests the `uintptr_t` overlap, and
its contract states non-overlap with `\separated`. In shipped builds:
- `require` and `require_msg` run in every build without
  `CANON_NO_REQUIRE`;
- `ensure` and `ensure_msg` run with `CANON_STRICT`, and otherwise in
  builds with neither `NDEBUG` nor `CANON_NO_REQUIRE`;
- `CHECKED_ASSERT_RESULT` checks in builds with neither `CANON_NO_REQUIRE`
  nor `NDEBUG`, and is nothing in the others. It checks with contract.h's
  `require_msg` where contract.h was included first, as ptr.h includes it,
  and with `<assert.h>`'s `assert` otherwise; before VERIFY-059, with
  `assert` alone.

A check that holds lets the proved code run after it. A check that fails
calls the contract handler. The default handler aborts. A handler of the
caller's own is required not to return, and nothing enforces it: if it
returns, the function runs on with its precondition false, outside the
proof. No job proves that a check's condition follows from its function's
precondition, so a check stricter than its contract would stop a call the
proof admits.

**`__FRAMAC__`, which Frama-C defines,** selects code no compiler build sees:
- **checked.h, bits.h:** the portable fallbacks. A GCC or Clang build uses
  the compiler's builtins unless `CANON_CHECKED_FORCE_FALLBACK` and
  `CANON_BITS_FORCE_FALLBACK` are set. An MSVC build takes checked.h's
  fallback, whose builtin test names only GCC and Clang, and bits.h's MSVC
  intrinsics at x64; at 32-bit x86, which lacks the 64-bit ones, bits.h's
  fallback too (VERIFY-179).
- **sizes.h:** `CANON_DEFAULT_ALIGN` is 16, as in a C99 build, because
  Frama-C does not support `_Alignof`. A C11 or later build uses
  `_Alignof(max_align_t)`, which is 16 on x86_64 and need not be elsewhere.
- **memory.h:** nothing: `mem_secure_zero` is the volatile loop in every
  build (until VERIFY-385, `memset_s` where the C library had it).
- **contract.h:** the default handler's body is a loop with no exit in place
  of its `fprintf`, `fflush` and `abort`, so that WP proves its
  `ensures \false` and `exits \false`.
- **priority_queue.h:** the queue instantiates `result__Bool_Error` from the
  same three macros a build's `CANON_RESULT(_Bool, Error)` expands to, with
  contracted prototypes of the type's ten functions placed before their
  definitions; it calls three of them. A `calls` clause names `algo_any_cmp`,
  any comparator that writes nothing (compare.h's 24 until VERIFY-427), and
  what the contracts say of the order is said to WP alone, by
  `CANON_WP_SAYS_`. Its function contracts are gated on
  `__FRAMAC__` too, which changes nothing for a compiler.
- **diag.h, stringbuf.h:** the three trusted declarations above.
- **lifetime.h:** one postcondition, at level 4 only.

**The standard and the compiler.** Frama-C's preprocessor is GCC at its
default standard, where the CMake builds are C99. Under Frama-C,
`__STDC_VERSION__` is C11 or later (sizes.h records it; Frama-C 25 with
GCC 13, the runner's version, gives 201710L), and `__GNUC__` is defined. A
branch on either that is not also gated on `__FRAMAC__` takes its C11 or
its GCC arm under Frama-C. The C11 arms reached are compile-time only:
`static_require` and vec.h's `VEC_ASSERT_TYPE` become `_Static_assert`.

**`-CC`** keeps the comments of macro bodies, so the annotations written
inside the macros reach Frama-C. The main jobs of vec_range, vec_fmt,
stack, array and hashmap use it, and so prove the macro-body contracts of
the macros their drivers instantiate (stack's instantiates vec, option and
result; array's, option and slice). The main jobs of slice, option,
result, borrow, deque and vec do not use it: those of option, result, deque
and vec prove the contracts their drivers state, and those of slice and
borrow the functions outside the macros. `7 · Proofs: -CC` proves the
macro-body contracts of these six families through drivers of its own, and
is the only proof of deque's, the borrowed slice's and the struct
instantiations'; of vec.h's three views and the priority queue's 17 typed
functions, whose goals that are left say that an element's bytes are valid or
apart, and are in functions CBMC checks; and of `algo/`'s and `util/`'s
functions ("The families of `7`", below). It runs on pushes to master that
change its paths, and on demand, not on pull requests. In `frama-c-vec` the vec macro's loop
annotations are stripped (VERIFY-039's block "Loop without annotations in
a macro body").

**Lifetime.** `frama-c-lifetime` runs `-DCANON_LIFETIME_DEBUG
-DCANON_LIFETIME_NO_ATOMICS`, lifetime.h's level 4, with no atomics. Levels
1 to 3 (C11 atomics, GCC builtins, MSVC intrinsics) are what most
lifetime-debug builds select, level 2 at C99 with GCC or Clang, and none is
proved; `lifetime-token-concurrency` tests levels 1 and 2, and CBMC
checks levels 1, 2 and 4 with one thread, for every value of the counter
(VERIFY-218). The other units
run without `CANON_LIFETIME_DEBUG`, so the containers' lifetime plumbing is
compiled out of them. A lifetime-debug build's `lt` fields and borrow
checks (CMake's `CANON_LIFETIME=debug`) are outside the proofs; the
`lifetime-debug` job tests them.

**Configuration macros no proof job sets:** `CANON_STRICT`,
`CANON_ARENA_DEBUG` (the arena's allocation statistics),
`CANON_NO_REGION_PARENT`, `CANON_RESULT_ANON_UNION`, and
`CANON_NO_GNU_EXTENSIONS`, which the CompCert job sets, and two of
`lifetime-token-concurrency`'s runs. The tests run with the first and with
`CANON_RESULT_ANON_UNION` in `1 · Build & test` (`options`, VERIFY-386).
Overridable bounds are proved at their defaults (in memory.h, region.h,
deque_impl.h, diag.h and sizes.h).

### Generic code: the instantiations proved

A macro-generated type is proved at the types its drivers instantiate:
- vec, deque, stack, vec_range and vec_fmt at `int`;
- array at `int` and 8, with a slice of `int`;
- slice and borrowed slice at `i32` (-CC);
- option at `int`, at `usize` within bitset, at `isize` within range, and
  at a struct through `DEFINE_OPTION_FUNCTIONS_AGGREGATE` (-CC's
  vec_struct);
- result at `int` with a test error type, and at `bool` with `Error`;
- the hash map with `u64` keys and `int` values, its option and result
  types, and `==` for the keys, with any hash function that writes nothing
  (since VERIFY-414);
- the priority queue's functions with elements of any size, and any comparator
  that writes nothing (since VERIFY-427);
- vec at a two-field struct of 16 bytes (-CC's vec_struct);
- vec's three views and the priority queue's typed functions at `int` (-CC's
  vec_slice and pq);
- `algo/`'s typed functions at `int`, map's from `int` to `int` and fold's with
  an `int` accumulator (-CC). Its generic functions take an element's size,
  and are proved for every size.

An instantiation at another type is not proved separately. The element's
size and alignment enter the goals, and an aggregate option uses another
macro.

### What a call that is refused leaves

A container's call can be refused: a push onto a full stack, a pop from an
empty one, an insertion past the end. Its contract says what the call returns
then, and that it changed nothing. The second part is said twice, for two
readers (VERIFY-405, VERIFY-407):

- as a frame, `assigns \nothing`, where the function's own code shows it. A
  reader sees it, and WP proves it. But where the function is *called*, WP takes
  what it may write in any of its cases, not what one case writes;
- as a result, `ensures unchanged: ...`. This a caller's proof can use.

| header | functions | what a refusal leaves as it was |
|--------|-----------|-----------|
| `vec_impl.h` | the pushes, pops, `insert`, `remove`, `append_array`, `extend`, `get`, `set`, the iterator's step | the length and the elements, or `*out` |
| `vec_range.h` | `extend_from_range` | the length and the elements |
| `stack.h` | the pushes and the pops | the length and the elements, or `*out` |
| `deque_impl.h` | the pushes and the pops at either end | the size, the end that the call moves, and the buffer or `*out` |
| `priority_queue.h` | the pushes, the pops and `remove_at`, and those that a type is given | the length and the elements' bytes |
| `pool.h` | the four that allocate | how many slots are in use |
| `range.h` | `range_skip` by nothing, or of an empty range | where it stands |
| `stringbuf.h` | the appends | the text: `failure_unchanged` when it does not fit, `unchanged` with nothing to append or no buffer |

`arena.h`'s allocations and the hashmap's `init`, `insert` and `remove` say it
of their own fields. `vmacros/vdrivers/callers_verify.h` has five callers that
fill a container, ask for more and go on; `7` proves them from the contracts
alone, in the family `callers`.

### What a call that works leaves

A proof says that a function does what its contract says, not that the contract
says enough. VERIFY-408 asked eighteen small callers, each of one thing that a
reader of a header takes for granted: what is pushed last is popped first; a bit
that was not named stays; a slot that the pool gives may be written. Eleven could
not be proved, for no contract said it. Since VERIFY-413 the contracts of ten of
them do, and since VERIFY-422 the eleventh's:

| header | what its contracts say of a call that works |
|--------|-----------|
| `queue.h` | first in, first out: `enqueue` puts an element behind the last and leaves the others where they are, `dequeue` gives the first, and each other moves up by one |
| `deque_impl.h` | a push at either end leaves the other elements as they were; and that a deque does not overlap its own buffer, nor `out` lie in it, is asked of the caller |
| `bitset.h` | `set`, `clear`, `toggle` and `assign` leave every other bit; what `is_disjoint` found; and which words `and` leaves, which bits `or` and `xor`, from what both bitsets held (VERIFY-422); how many bits are set, and which one each search finds (VERIFY-455); and that `set_all` sets each (VERIFY-457) |
| `pool.h` | a slot may be written, all of it, and lies at a multiple of the default alignment (VERIFY-440); which slot `pool_get_const` gives, and what the views of bytes hold (VERIFY-435) |
| `arena.h` | where a block of `arena_try_alloc` lies, and that the arena keeps its buffer; where the free bytes start (VERIFY-435); and that every block lies at a multiple of its alignment (VERIFY-440) |
| `memory.h` | the bytes that `mem_set`, `mem_swap_buf` and the four that take a view leave; what `mem_is_all` and `mem_is_zero` found |
| `slice.h` | how much a typed view's `take` takes, and where the bytes of a view start |
| `stringbuf.h` | `append_n` takes a text that fits |
| `priority_queue.h` | `pop` and `peek` give the front element; no element comes before it, for a comparator that is an order; and no call loses an element or makes one up (VERIFY-427) |
| `vec_impl.h` | what `remove_option` leaves, as `remove` does; and that a vector without a buffer, cut at 0, is the empty view (VERIFY-435) |
| `borrow.h` | what `borrowed_str_from_cstr` views, and what a cut of a borrowed string is (VERIFY-435) |
| `ptr.h` | the distance to one past an object's end, as well as into it; what `ptr_is_aligned` answers (VERIFY-435); and that a size or an address rounded is a multiple, and which one (VERIFY-440) |

The eighteen are proved on every push, from the contracts alone, in 7's family
`callers`, beside the five of the refused calls and four of VERIFY-435's. What a caller still cannot take
from a contract: that `mem_secure_zero` leaves zeros, which it writes through a
pointer to volatile, whose contents WP does not follow; and what "They do not
say" names under each header below.

### Machine models

A proof holds at the sizes, alignments and byte order that Frama-C is told of
(`-machdep`). `4`, `5` and `6` prove every unit at x86-64: 64-bit pointers and
`long`, a signed `char`. Two jobs of `4` add a model: `frama-c-arena-32`, `arena.h` at
i386, and `frama-c-win64`, `memory.h` and `bits.h` at 64-bit Windows. Then:

| class | models | what is proved | where |
|:--|:--|:--|:--|
| ILP32 | Cortex-M4, read with `-enums gcc-short-enums`; 32-bit Arm Linux; RV32 bare metal; big-endian PowerPC Linux; Frama-C's `ppc_32`, big-endian | the ten units of `core/`, `saturating.h`, and the order of `compare.h`'s comparators | `11`, pins `tools/machdeps/pins/<unit>.ilp32.txt` |
| ILP32, `char` signed | SPARC LEON3; TriCore TC39x | the same | `11`, `<unit>.ilp32s.txt` |
| LP64 | RV64 bare metal; RV64 Linux; AArch64 Linux | the same | `11`, `<unit>.lp64.txt` |
| LLP64 | 64-bit Windows | the same | `11`, `<unit>.llp64.txt` |
| Cortex-M4 | the same model as above | the sixteen units of `semantics/` and `data/` | `10`, weekly and when they change, `<unit>.cortex_m4.txt` |
| Cortex-M4 | the same | the families of `7`: the functions that macros make, `algo/` and nine headers of `util/` | `7`, `vmacros/vdrivers/cc_pins/cortex_m4/<family>.txt` |
| 16-bit `int` | MSP430X's small model | the thirteen units that a 16-bit `size_t` allows (Tier 1 refuses it) | `10`, weekly and when they change, `<unit>.ip16.txt` |

So each of the 28 units is proved at the Cortex-M4 too, and so is each family of `7`:
`saturating.h` and the families since VERIFY-437. What is made or used at other types and
options than its job has is not proved there either.

**What a model leaves** is what x86-64 leaves, or less: where `char` is unsigned, the
first part of what `arena_alloc_zero` and `arena_alloc_aligned_zero` say of their zeros
is proved. But these goals are left at a model and proved at x86-64. Each is argued, and
`tools/machdeps/check_pins.py` allows no other:

<!-- trace.py: models -->

| unit or family | at | goals | argued in |
|:--|:--|:--|:--|
| `filter` | Cortex-M4 (`7`) | `algo_filter_assert_moved_part1` | VERIFY-444 |
| `reverse` | Cortex-M4 (`7`) | `algo_reverse_assert_to_left`; `algo_reverse_assert_to_right` | VERIFY-444 |
| `unique` | Cortex-M4 (`7`) | `algo_unique_assert_moved_part1` | VERIFY-444 |
| `diag` | MSP430X's 16-bit model (`10`) | `diag_push_valid_diag_ensures_push_frames_preserved_part11`; `diag_push_valid_diag_ensures_push_frames_preserved_part12`; `diag_push_valid_diag_ensures_push_shift_semantics_part05` | VERIFY-386 |
| `hashmap` | Cortex-M4 (`10`) | `hashmap_find_ensures_not_part1`, in one run and not in the next | VERIFY-449 |
| `hashmap` | Cortex-M4 (`10`) | `hm_home_ensures_home` | VERIFY-444 |
| `hashmap` | MSP430X's 16-bit model (`10`) | `hm_home_ensures_home` | VERIFY-444 |
| `vec-range` | Cortex-M4 (`10`) | `vec_int_extend_from_range_loop_invariant_5_preserved_part3` | VERIFY-212 |
| `vec-range` | Cortex-M4 (`10`) | `vec_int_extend_from_range_loop_invariant_5_preserved_part4`, in one run and not in the next | VERIFY-421 |

<!-- trace.py: end -->

What these proofs rest on, and what they do not show:

- **The model files are trusted.** All but Frama-C's two are made from the targets'
  compilers by Frama-C's `make-machdep`, and `10 · Machine models` makes each again and
  fails if one differs (`tools/machdeps/README.md`). A size that it got wrong would make a
  proof wrong too.
- **Frama-C keeps the host's macros**, `__x86_64__` among them, beside the target's. No
  proved header asks for an architecture, a data model or a byte order, so that nothing
  proved depends on them.
- **`int32_t` is `int` under Frama-C at every model**, where the compilers for Cortex-M4 and
  RV32 make it `long`: the same size and sign, but another type to a pointer.
- **The default alignment is a C99 build's**, 16, at every model. A C11 or later build has
  `_Alignof(max_align_t)`, which is 8 for the Cortex-M4 and 32-bit Arm Linux: that value is not
  proved.
- **Byte order is not modelled.** WP's memory models do not represent it, so that a big-endian
  model shows the ABI's other facts. The tests run on big-endian targets.
- As at x86-64: the proofs do not cover the compiler, threads or atomics.

Which targets run the tests, and which only compile them, is in
[`architectures.md`](architectures.md).

### The other builds, and what each is evidence for

| build | configuration | evidence for |
|-------|---------------|--------------|
| the proof jobs | as above | the contracts, in this configuration |
| `coverage` | GCC 14, Debug, `-DCANON_NO_REQUIRE` and both `FORCE_FALLBACK` flags | MC/DC of the proved paths (`docs/traceability.md`) |
| `gcc-analyzer` | GCC 14, Debug, each test as CMake compiles it, `-fanalyzer` added; since VERIFY-159 both `FORCE_FALLBACK` flags, the code the proofs are of | the paths GCC's analyzer finds within each file (NULL dereferenced, leaks, accesses out of bounds, values uninitialized), each listed (since VERIFY-156) and, in the repository, pinned by file and kind in `tools/analyzers/pins.txt` with the record that argues them, a difference failing the job (since VERIFY-159); none in the library's headers; no claim that it finds all |
| `msvc-analyze` | MSVC, Debug, as the Windows build, `/analyze` and `/analyze:WX-` added | what MSVC's code analysis finds, each listed (since VERIFY-157) and, in the repository, pinned by file and code as GCC's are (since VERIFY-159); none in the library's headers, two in a function one of its macros defines, which MSVC places at the test's line that expands it; no claim that it finds all |
| `clang-analyzer` | Clang 18, Debug, each test as CMake compiles it, both `FORCE_FALLBACK` flags, `clang --analyze` with every checker Clang enables by default for C, and since VERIFY-190 `-analyzer-opt-analyze-headers` | what Clang's static analyzer finds within each test's file: the library's code reached through the test's calls, and since VERIFY-190 each function of the headers the test includes, analyzed from its entry with its arguments unknown; each finding listed and, in the repository, pinned by file and checker as GCC's are (since VERIFY-160); none in the library's headers since VERIFY-163, whose change took away the one there, reached only if a contract's handler returned; no claim that it finds all |
| `compcert` | CompCert 3.18 on x86_64, `-fall -DCANON_NO_GNU_EXTENSIONS` and both `FORCE_FALLBACK` flags ("`compcert`'s flags" below); since VERIFY-144 also with none of the three, with `CANON_NO_GNU_EXTENSIONS` alone and with the two `FORCE_FALLBACK` flags alone, each test also preprocessed by ccomp under each and compared with its preprocessing without flags; `require` on | the portable C99 paths compile under CompCert, a verified compiler, and pass the tests; informational (`continue-on-error`) and on the upstream repository only, so a failure blocks nothing |
| `compcert-targets` | CompCert 3.18 built for `arm-linux`, `aarch64-linux`, `ppc-linux`, `x86_32-linux` and `rv64-linux` with Ubuntu's cross toolchains, the tests run under qemu-user (natively at x86), and since VERIFY-150 `aarch64-linux` also natively on GitHub's arm64 runner; and for `rv32-linux`, the tests compiled to objects with picolibc's headers; `compcert`'s flags, and at `arm-linux` `-U__REDIRECT -U__REDIRECT_NTH` | the same paths compile under CompCert at five more of its Linux targets and pass the tests there, 63 of 63, and 56 of 63 compile at a sixth, RISC-V 32, where picolibc's headers keep seven from it (six before VERIFY-174); each target held to its pin (VERIFY-115, VERIFY-311); at AArch64 on an Arm processor, 62 of 63, held since VERIFY-151: `diag_test` stops on CompCert 3.18's issue #614, which QEMU's user mode, leaving the stack pointer's alignment check out, runs; informational, as `compcert` |
| `compcert-bare` | CompCert 3.18 built for `arm-eabihf` and `arm-eabi` (Cortex-A9), `armv7r-eabihf` (Cortex-R5F; and since VERIFY-203 Cortex-R52, Armv8-R's 32-bit state, for which CompCert has no configuration: its Armv7-R code, built again with the R52's flags for GCC), `armv7m-eabihf` (Cortex-M7) and `armv6-eabihf` (ARM1176), with Ubuntu's `arm-none-eabi` GCC and picolibc; each test built by ccomp and run on QEMU's model of the core through semihosting; `compcert`'s flags, and `errno` through `canon_errno` | the same paths build under CompCert at five of its bare-metal Arm configurations and pass the tests there, on six cores, 57 of 63 at each, the six others kept by what the tests include (`<math.h>`, threads) or picolibc on bare metal does not give; each held to its pin (VERIFY-117), the Cortex-R52 since VERIFY-204, to what VERIFY-203's run measured; informational, as `compcert` |
| `compcert-ppc` | CompCert 3.18 built for `ppc-eabi`: 32-bit PowerPC, big-endian, the embedded ABI with the FPU, with the `powerpc` job's GCC 13.3 and newlib 4.4, built from Ubuntu's source packages; each test built by ccomp, linked as `powerpc` links its tests at `ppc`, and run under psim, GDB's PowerPC simulator; `compcert`'s flags | the same paths build under CompCert on bare-metal PowerPC and pass the tests there: 58 of 63 run, held to that (VERIFY-120, VERIFY-311, VERIFY-317), each other named with its reason, newlib's `__func__` undone for ccomp by a header given with `-include`; informational, as `compcert` |
| `compcert-armeb` | CompCert 3.18 built for `armeb-linux`: Armv7-A, its data big-endian, the hard-float ABI, with the `armeb` job's GCC 13.3 and glibc 2.39, built from Ubuntu's source packages; each test compiled by ccomp and run under qemu-user in that toolchain's sysroot; `compcert`'s flags | the same paths compile under CompCert on big-endian 32-bit Arm Linux and pass the tests there: 63 of 63 run, held to that (VERIFY-122, VERIFY-311, VERIFY-317); informational, as `compcert` |
| `compcert-macos` | CompCert 3.18 built for `aarch64-macos` on `macos-latest` (Apple silicon) and for `x86_64-macos` on `macos-15-intel`, each on its runner, Apple's cc preprocessing, assembling and linking; OCaml and opam from Homebrew; each test compiled by ccomp and run natively; `compcert`'s flags, and a header of the job's own given first (`architectures.md` says why) | the same paths compile under CompCert on macOS and pass the tests there, Apple Clang's run on the same runners the baseline: 62 of 63 at each, held to that (VERIFY-125, VERIFY-311, VERIFY-317), `lifetime_token_test` needing POSIX barriers, which macOS does not have; at `aarch64-macos` under 3.18, 41 of 63, held since VERIFY-149, 21 tests stopping on a bus error, CompCert 3.18's AArch64 prelude storing through a stack pointer 8 mod 16 (its issue #614, fixed on master by #617 after the release, VERIFY-148), a step reading each function's prelude in ccomp's assembly there and at `aarch64-linux`; informational, as `compcert` |
| `compcert-cygwin` | CompCert 3.18 (since VERIFY-153) built for `x86_64-cygwin` under Cygwin on `windows-latest`, Cygwin's GCC preprocessing, assembling and linking; Cygwin's OCaml, opam 2.6.1 built from its release, Coq at 8.16.1 (pinned since VERIFY-154: Rocq 9.2.0's own build fails under Cygwin) and the rest from opam; each test compiled by ccomp and run natively; `compcert`'s flags, and a header of the job's own given first (`architectures.md` says why) | the same paths compile under CompCert on Windows under Cygwin and pass the tests there, Cygwin's GCC's run (`cygwin`, `ci.yml`) the baseline: 63 of 63, held to that (VERIFY-132, VERIFY-311, VERIFY-317); informational, as `compcert` |
| `compcert-bsd` | CompCert 3.18 (since VERIFY-155) built for `x86_64-bsd` and, since VERIFY-138, for `x86_32-bsd` on 64-bit FreeBSD's 32-bit libraries, in FreeBSD 15.1, FreeBSD's own image under QEMU and KVM on `ubuntu-24.04`, FreeBSD's cc preprocessing, assembling and linking; opam, GMP, pkgconf and bash from FreeBSD's packages, OCaml, Coq and the rest from opam; each test compiled by ccomp and run in FreeBSD; `compcert`'s flags, a header of the job's own given first (`architectures.md` says why), and `-lpthread` for a test that includes `<pthread.h>` | whether the same paths compile under CompCert on FreeBSD and pass the tests there, FreeBSD's Clang's run (`freebsd`, `ci.yml`, at `-m32` for `x86_32-bsd`) the baseline: 63 of 63 at each, held to that (VERIFY-137, VERIFY-139, VERIFY-311, VERIFY-317); at `x86_64-bsd`, since VERIFY-145, also with none of the three flags, with `CANON_NO_GNU_EXTENSIONS` alone and with the two `FORCE_FALLBACK` flags alone, each test's preprocessing by ccomp compared: 63 of 63 with the two `FORCE_FALLBACK` flags, 23 of 63 without them, held to that since VERIFY-146; informational, as `compcert` |
| `build` (GCC, Clang, MSVC), sanitizers, `fuzzing`, `valgrind`, `mingw`, `clang-cl`, `cygwin`, `freebsd`, `win32`, `win-arm64` | compiler defaults, `require` on | the shipped configurations, on the tests and fuzz inputs. GCC and Clang run checked.h's and bits.h's builtins, not the proved paths; MSVC runs checked.h's fallback and, at x64, bits.h's intrinsics but popcount's fallback (VERIFY-182); at Win32 (`win32`, VERIFY-179) and ARM64 (`win-arm64`, VERIFY-265), bits.h's fallback, the proved paths. What UndefinedBehaviorSanitizer finds ends the program, and so fails the test, since VERIFY-331: until then it was printed and the test passed. A canary holds it |
| `tcc` | TinyCC 0.9.27, Ubuntu's tcc, on x86-64 Linux: C99, no `__GNUC__`, no optimiser; Release and Debug, each also at `CANON_LIFETIME=debug`; `require` on | the tests compiled by a compiler of its own and run, on the proved paths without a flag: checked.h's and bits.h's fallbacks, and at `CANON_LIFETIME=debug` lifetime.h's level 4, the plain counter; tcc compiles a `static inline` function only where it is called, so of each header it checks the functions the tests call; fails the push (since VERIFY-263) |
| `build-32bit`, `freebsd`'s `-m32` legs, `win32`, `musl`, `build-arm64`, `armhf`, `armhf-native`, `armhf-v8`, `armel`, `armeb`, `big-endian`, `big-endian-32`, `ppc64`, `e5500`, `microblaze`, `loongarch64`, `hexagon`, `older-linux` | i386, on Linux and on FreeBSD's 32-bit libraries (VERIFY-137), Windows' 32-bit ABI with MSVC (VERIFY-179), Alpine's musl, AArch64, 32-bit Arm on GitHub's Arm processor (`armhf-native`, VERIFY-189), 32-bit Arm built for Armv8-A under qemu's `max` CPU (`armhf-v8`, VERIFY-202), 32-bit Arm on ARM9 and ARM11 cores under qemu, Ubuntu's armel GCC and glibc (`armel`, VERIFY-304), and under qemu 32-bit Arm, its data little- and big-endian (`armeb`: GCC 13.3 and glibc 2.39 built from Ubuntu's source packages, VERIFY-121), s390x, 32-bit PowerPC, on the PowerPC 750, the RAD750's core (VERIFY-267), and 64-bit PowerPC big-endian with the ELF V1 ABI and little-endian with ELF V2 (`ppc64`, VERIFY-264), and big-endian on the e5500, the RAD5545's core (`e5500`: GCC 13.3.0 and glibc 2.39 built for it from Ubuntu's source packages, VERIFY-268), and MicroBlaze, big- and little-endian, on QEMU's MicroBlaze configured as GCC's smallest (`microblaze`: GCC 13.3.0 and glibc 2.39 built from Ubuntu's source packages, VERIFY-269), and LoongArch64, LP64D, on QEMU's `la464` (`loongarch64`: Ubuntu's cross GCC 13.3 and glibc 2.39, VERIFY-282), and SuperH's SH-4, the PowerPC 440 and the 68020, each on QEMU's model of it (`older-linux`: Ubuntu's cross GCC 13.3 and glibc 2.39, VERIFY-447) | the tests on those platforms |
| `cortex-m` | Cortex-M0+, Cortex-M4, Cortex-M7 (since VERIFY-206), Cortex-M33 and Cortex-M55 (since VERIFY-303) under QEMU: Ubuntu's GCC 13.2 with newlib and picolibc, the Arm GNU Toolchain's GCC 15.3 with newlib; CMake's four build types | the tests on those cores; each that does not pass pinned with the reason |
| `msp430` | MSP430X under the GDB simulator: TI's GCC 9.3.1 with its newlib; the small and large memory models; CMake's four build types | the tests below Tier 1 at a 16-bit `int`, and 16- and 20-bit `size_t`s; each that does not pass pinned with the reason |
| `aarch64` | bare-metal AArch64 under QEMU: Ubuntu's GCC 13.3 with picolibc, compiled for Cortex-A78AE and Cortex-R82 and run on QEMU's `max` CPU (QEMU models neither core); CMake's four build types | the tests with no operating system, of the code GCC generates for each core; each that does not pass pinned with the reason |
| `cortex-r` | bare-metal Cortex-R5F and Cortex-R52 on QEMU 8.2's models of both, on its empty machine: Ubuntu's GCC 13.2 with picolibc, Thumb-2 and the hard-float ABI; CMake's four build types | the tests with no operating system on Arm's 32-bit real-time cores, Armv7-R and Armv8-R AArch32, the R52's at EL2; each that does not pass pinned with the reason (`tools/cortexr/pins.txt`, VERIFY-113) |
| `armv4t` | the ARM7TDMI's architecture, bare metal, on QEMU 8.2's ARM925T: Ubuntu's GCC 13.2 with picolibc, `-mcpu=arm7tdmi`, in ARM state and in Thumb state; CMake's four build types | the tests with no operating system in Armv4T's code and Thumb-1, soft float, each binary checked to be Armv4T's; each that does not pass pinned with the reason (`tools/cortexr/pins.txt`, VERIFY-447) |
| `riscv` | bare-metal RISC-V 32 and 64 (RV32IMAC, RV64IMAC) on QEMU 8.2's `virt` machine: Ubuntu's GCC 13.2 with picolibc, the `embedded` job's flags; CMake's four build types | the tests with no operating system at both widths of RISC-V, soft float, plain `char` unsigned, a 16-byte `long double`, each binary checked to be RISC-V of the core's width with the soft-float ABI; each that does not pass pinned with the reason (`tools/riscv/pins.txt`, VERIFY-211) |
| `avr` | AVR's ATmega1284P under simavr 1.6: Ubuntu 26.04's avr-gcc 14.3 at `-mdouble=64` with avr-libc 2.2.1, on the `ubuntu-26.04` runner; stdout and the exit status through `tools/avr/support.c`, on USART0 (VERIFY-213); CMake's four build types | the tests below Tier 1 on an 8-bit core, at a 16-bit `int`, pointers and `size_t`, a 64-bit `double` in software (GCC's libf7) and the constants in RAM, each binary checked to be AVR's `avr51`, compiled with the MCU's flags; each that does not pass pinned with the reason (`tools/avr/pins.txt`) |
| `wasm` | WebAssembly, `wasm32-wasi`: Ubuntu's clang 18 with wasi-libc and clang's WebAssembly runtime library, wasi-libc's headers alone; each test run by Ubuntu's Node.js 18 through its WASI, preview1 (`tools/wasm/run.mjs`), the directory it runs in its root (VERIFY-266); CMake's four build types | the tests at 32-bit pointers, `long` and `size_t`, with a 16-byte `long double` in software and no threads, signals, `setjmp` or temporary files, each binary checked to be WebAssembly and each file of its test compiled for `wasm32-wasi` with wasi-libc's headers alone; each that does not pass pinned with the reason (`tools/wasm/pins.txt`) |
| `renesas` | RH850 and RX under GDB's V850 and RX simulators: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages; RH850 under Renesas' RH850 ABI, with the FPU and without; the RX600 with `-m64bit-doubles`, with the FPU (and so finite math), without it, and without it with big-endian data, those two linked with the libraries built without the FPU (VERIFY-111); CMake's four build types, RX's Debug without `-g` | the tests where an 8-byte object is aligned to 4, with plain `char` signed (RH850) and unsigned (RX), on big-endian data with no operating system (RX); that the binaries without the FPU hold none of its instructions, and their libraries none, where GCC's own hold some; each that does not pass pinned with the reason |
| `superh` | SuperH's SH-2 and SH-2A under GDB's simulator of them: GCC 13.2 and newlib 3.3, Ubuntu's own packages (`-m2`, `-m2a`); CMake's four build types | the tests where an 8-byte object is aligned to 4, on big-endian data with no operating system, without an FPU (SH-2) and with one (SH-2A), each binary checked to be SuperH's, of the variant's instruction set; each that does not pass pinned with the reason (`tools/renesas/pins.txt`, VERIFY-447) |
| `leon` | SPARC LEON3 under QEMU's `leon3_generic`, and ERC32 under GDB's simulator of it, SIS: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages for `sparc-elf`, `-mcpu=leon3` and `-mcpu=v7`; a start file, system calls and linker scripts of its own (VERIFY-207, VERIFY-208); CMake's four build types | the tests on big-endian SPARC V8 and V7 with no operating system, its register windows and its traps on unaligned access, plain `char` signed, each binary checked to be 32-bit big-endian SPARC; each that does not pass pinned with the reason |
| `gaisler` | Gaisler's own toolchains, fetched from Gaisler, their SHA-256 pinned: BCC2 2.3.1 (GCC 13.2.1, newlib 4.4.0) for LEON, and NCC 1.0.11 (GCC 10.2.0, newlib 3.3.0) for NOEL-V, probed, report only (VERIFY-270); the LEON3 tests with BCC2 under QEMU's `leon3_generic`, with the `leon` job's start file, system calls and linker script, `-mcpu=leon3` (VERIFY-271), and in BCC2's own board support package, as pinned (VERIFY-274, VERIFY-275); the RISC-V tests with NCC on QEMU's `virt` machine, at the `riscv` job's cores and flags, with `tools/riscv/`'s start file, system calls and linker scripts, as pinned (VERIFY-276, VERIFY-277); CMake's four build types | the tests with the LEON vendor's compiler and C library, each binary checked as at `leon`, and with NOEL-V's vendor's, each checked as at `riscv`; each that does not pass pinned with the reason, BCC2's lines of `tools/leon/pins.txt` and NCC's of `tools/riscv/pins.txt` |
| `mips` | MIPS under QEMU's `malta`: PIC32MX's M4K on a 4KEm and Mongoose-V's R3000 on a 24Kf; GCC 13.3 and newlib 4.4 built from Ubuntu's source packages for `mips-elf`, `-march=m4k -EL -msoft-float` and `-march=r3000 -EB`; a start file, system calls through QEMU's semihosting (UHI) and a linker script of its own (VERIFY-209); CMake's four build types | the tests on MIPS32 release 2, little-endian, with soft float, and on MIPS I, big-endian, with the FPU, with no operating system, an exception (an unaligned access among them) ending a run, plain `char` signed, each binary checked to be 32-bit MIPS of the core's byte order and instruction set; each that does not pass pinned with the reason |
| `xtensa` | ESP8266's LX106 under QEMU's `sim` machine: Ubuntu's GCC 13.2 and picolibc 1.8.6 for `xtensa-lx106-elf`, with the 24 routines its libgcc lacks built from GCC 13.3's own `lib1funcs.S` and `tools/xtensa/libgcc.c`; a start file, system calls through QEMU's semihosting (SIMCALL) and a linker script of its own (VERIFY-210); CMake's four build types | the tests on Xtensa's CALL0 ABI, little-endian, with soft float and no divide instruction, with no operating system, an exception (an unaligned access among them) ending a run, plain `char` unsigned, each binary checked to be 32-bit little-endian Xtensa; each that does not pass pinned with the reason |
| `powerpc` | 32-bit PowerPC under psim, GDB's PowerPC simulator: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages, with the FPU and without; a start file of its own and the linker's script with each section of data ending on a word, for psim (VERIFY-119); CMake's four build types | the tests on big-endian data with no operating system, an 8-byte object aligned to 8, plain `char` unsigned, at either floating-point ABI, each binary checked to be of the variant's; each that does not pass pinned with the reason |
| `c-standards` | C11, C17 and C23 with GCC 14 and Clang, Debug, sanitizers on | the tests at those standards, where the C11 arms are compiled (`_Alignof(max_align_t)`, `_Static_assert`) |
| `21 · C++` (`cpp.yml`) | the tests compiled as C++17, C++20 and C++23 at the C builds' warnings: GCC 13.3, GCC 14 and Clang 18 on Linux, Release, and Debug with sanitizers (`linux`); Ubuntu's GCC 13.2 for the `cortex-m` job's five cores under QEMU, with newlib and picolibc, C++17 and C++23, CMake's four build types, `-fno-exceptions -fno-rtti -nostdlib++` (`cortex-m`); Apple Clang, as on Linux (`macos`), and MSYS2's GCC at C++17 and C++23 (`mingw`), since VERIFY-336; MSVC at x64 and ARM64, C++20 and its latest, and at C++17 `test/cpp/`'s tests alone (`msvc`), since VERIFY-338 | that a C++ program can include each public header, before and after the C++ standard library, and gets from it on the tests' inputs what a C program does; that a C and a C++ file of one program give the types one layout, pass them by value both ways and share one contract handler; that a container and a Result refuse a type whose copies are not bytes; that each header compiles alone, and those a build without a C library can use, 77 of 88, call only what they call as C (`headers`). The proofs are of the C reading: where C++ reads another word, those `core/primitives/types.h` lists ("C++"), `result_impl.h`'s two constructors, `diag_init`, `RANGE_FOR`, `ALIGN_OF` and `static_require`, these tests are the evidence |
| `22 · CodeQL` (`codeql.yml`) | CodeQL 2.27.7, pinned by SHA-256: `cpp`, each test as CMake compiles it with GCC 13.3 in Debug, the queries of `security-and-quality`; `cpp-portable`, the same with both `FORCE_FALLBACK` flags and `CANON_LIFETIME=debug`; `actions`, the workflows; `python`, the scripts, the queries of `security-extended` | what CodeQL's queries find in the library and its tests, in the workflows and in the scripts, each listed (since VERIFY-350) and pinned by file and query in `tools/codeql/pins.txt` with the record that argues it, a difference failing the job (since VERIFY-353; `cpp-portable` since VERIFY-355); none in the library is a defect; the ACSL annotations its query for commented-out code takes for code are counted apart; each job's canary, a known defect, says whether the queries ran; no claim that it finds all |
| `23 · Mutation tests` (`mutation.yml`), by hand before a release | TinyCC and GCC 13.3, on x86-64 Linux: one small wrong change at a time in each header, and its own tests built and run with it in up to five builds (`tools/mutation/`, VERIFY-419) | whether a test fails where the code is wrong, which coverage does not say; each change that none notices is explained in `tools/mutation/left.txt` |
| `20 · ThreadX` (`threadx.yml`) | Canon-C's adapter, `integrations/threadx/canon_threadx.h`, and the guide's two examples, with Eclipse ThreadX v6.5.2.202603's own code, fetched at its tag's commit and checked file by file: on ThreadX's Linux port at x86-64 and i386; under QEMU on its ports for the Cortex-M0, M4, M7, M33 and M55, the Cortex-R5 and R52, and 32-bit and 64-bit RISC-V; on its ports for several cores, Linux's and the Cortex-A9's; and on its Windows ports with Visual C++ | that the adapter does on ThreadX what its guide says (`docs/threadx/README.md`): each status becomes the `Error` named there, a call ThreadX refuses reaches the contract handler, a failed check stops its own thread or, outside one, everything, and an arena fits its byte pool (VERIFY-320 to VERIFY-327, VERIFY-341, VERIFY-343, VERIFY-345); and what the static analyzers find in it, MISRA C:2012's addon among them (VERIFY-332). No proof covers it |
| `embedded` | Cortex-M, RV32, RV64 and AVR, bare metal | that the headers and tests compile there; nothing runs |
| `arc` | ARCv2 EM (`em4`), ARCv2 HS (`hs38`) and ARCompact ARC700, bare metal: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages | that the headers and tests compile there; this job runs nothing: GDB and Ubuntu's QEMU do not simulate ARC, and the next one builds Synopsys's |
| `arc-qemu` | ARCv2 EM (`em4`) and HS (`hs38`), bare metal: the `arc` job's toolchain, on Synopsys's QEMU for ARC, built from its source (VERIFY-305) | the tests at the four build types, through semihosting with newlib's nSIM system calls and `tools/arc/exit.c`'s exit, after a probe that QEMU carries a program's output and exit status and that a halt counts as one (VERIFY-306): held to `tools/arc/pins.txt` since VERIFY-307, 60 of 63 passing at each |
| `tricore` | TriCore 1.6.1 (`tc161`, `-mcpu=tc27xx`) and 1.6.2 (`tc162`, `-mcpu=tc39xx`), the AURIX TC2x's and TC3x's cores, bare metal: the community's GCC 13.4.1, binutils 2.40.50 and newlib 4.2.0 with libgloss's libos, built from the three commits its tag 13.4.1 pins (`tools/tricore/build-toolchain.sh`), on Ubuntu's QEMU 8.2's `tricore_testboard` (VERIFY-308) | the tests at the four build types, each test's output and exit status read from its memory through QEMU's GDB stub, its files served from the host's there (VERIFY-309), a trap ending it as one, never as a pass (`tools/tricore/tricore.py`), after a probe that the stub carries a program's output, exit status and files, and two controls, `abort()` and a trap: held to `tools/tricore/pins.txt` since VERIFY-310, 62 of 63 passing at each core and build type |
| `dspic` | XC-DSC's virtual devices `generic-16dsp` and `generic-16bit`, dsPIC's and PIC24's core: Microchip's XC-DSC 4.00, fetched from Microchip, its SHA-256 pinned | the platform tiers at a 16-bit `size_t`, as at AVR, and the compiler's version, devices, type sizes and optimization levels as pinned (`tools/dspic/probe.pinned`); measured at VERIFY-107's run 1, enforced since VERIFY-108 |
| `arm64_32` | watchOS's arm64_32, the Apple Watch's AArch64 with 32-bit pointers, `long` and `size_t`: Xcode 26.6's clang and watchOS 26.5 SDK, on `macos-26` | that the headers and tests compile there, and what the toolchain is and its types as pinned (`tools/arm64_32/probe.pinned`); nothing runs, since only a watch runs arm64_32 code; measured at VERIFY-280's run 1, enforced since VERIFY-281 |
| `e200` | NXP's PowerPC e200 with VLE, bare metal: the e200z0, and the e200z4 in VLE and in Book E's encoding, each without and with its floating-point unit: NXP's GCC 4.9.4 (`powerpc-eabivle`), binutils 2.28 and newlib 2.2.0, built from the projects' releases, their SHA-256 NXP's copies', and NXP's patches, each file's SHA-256 pinned (`tools/e200/`) | that the headers and tests compile there, and what the compiler is and its types (`tools/e200/probe.sh`); nothing runs, since no emulator runs VLE code; measured at VERIFY-283's run 1, 92 of the 229 units, at VERIFY-284's, 222, and at VERIFY-285's, 229, 228 at `-O2` in VLE; enforced since VERIFY-287, the probe as pinned and `random_test.c`'s three failures at `-O2` in VLE as NXP's compiler's (`tools/e200/compile.pinned`) |
| `c6000` | TI's C6000 DSPs, bare metal: the C66x, the C674x and the C64x+, little-endian, and the C66x big-endian: TI's C6000 compiler, `cl6x`, of its Code Generation Tools 8.5.0.LTS, fetched from TI, its SHA-256 TI's (`tools/c6000/`) | that the headers and tests compile there with a compiler that is not GCC, and what the compiler is and its types (`tools/c6000/probe.sh`); nothing runs, since no emulator runs C6000 code; measured at VERIFY-288's run 1 and VERIFY-289's run 2, reported only; enforced since VERIFY-290, the probe as pinned (`tools/c6000/probe.pinned`) |
| `c29` | TI's C29x, bare metal: `-mcpu=c29.c0` at the FPU settings f32, f64 and none: TI's C29 compiler, `c29clang`, of its Code Generation Tools 2.2.2.LTS, built on Clang, fetched from TI, its SHA-256 TI's (`tools/c29/`) | that the headers and tests compile there, at a target with no lock-free atomic, and what the compiler is and its types (`tools/c29/probe.sh`); nothing runs, since no emulator runs C29 code; measured at VERIFY-291's run 1, reported only; enforced since VERIFY-292, the probe as pinned (`tools/c29/probe.pinned`) and `lifetime_test.c`'s nine compiles pinned to fail (`tools/c29/compile.pinned`) |
| `cheri` | CHERI-RISC-V under its pure-capability ABI, CheriABI, for CheriBSD: CHERI Clang, in Cambridge's CHERI SDK image, `ctsrd/cheribsd-sdk-qemu-riscv64-purecap`, build 397, pinned by its digest, at `-march=rv64gcxcheri -mabi=l64pc128d`, as is and with `-Wcheri` (`tools/cheri/`) | how far the headers and tests compile where every pointer, and `uintptr_t`, is a capability and `size_t` is not (`docs/implementation-defined.md`, sections 3 and 4), and what the compiler is and its types (`tools/cheri/probe.sh`); nothing linked or run; reported only at VERIFY-297's run 1, enforced since VERIFY-298, the probe pinned (`tools/cheri/probe.pinned`); the addresses that run 2 found subtracted as `uintptr_t`, on `usize` since VERIFY-299 |
| `cheri-run` | the same image and compiler; the tests built by CMake on the runner through `tools/cheri/cc-docker`, CHERI Clang in the container as root, linked with LLD, and run in the image's CheriBSD under QEMU-CHERI, booted with the QEMU command `cheribuild.py run-riscv64-purecap --pretend` prints (`tools/cheri/vm.py`, `run-tests.sh`, `run-in-vm.sh`) | what compiles for CheriABI and still faults there, where a pointer made from an address has no tag: each test's status, each passing; enforced since VERIFY-302, reported only at VERIFY-300's and VERIFY-301's runs |
| `examples` (`17 · README examples`) | the README's Usage, its `my_types.h` and `main.c` as shown, built with the runner's GCC and Clang at `-std=c99 -Wall -Wextra -Wpedantic -Werror` and run, and since VERIFY-335 its `main.cpp` at `-std=c++17`; each example's "WITH Canon-C" block compiled in its scaffold (`tools/readme/`), at `-O0` and `-O2`; each SAFE block of `CHEATSHEET.md` compiled in its scaffold (`tools/cheatsheet/`), with the headers its entry names, at `-O0` and `-O2`; and since VERIFY-387 each block of code in the headers' comments, 302 in 82 headers, built with its setup (`tools/header_examples/`) and run | that Usage builds and does what its text says, and that each example's code compiles as the README shows it, with what it includes: since VERIFY-109, which found four that did not include what they used; that each cheatsheet form compiles as shown, with the headers its entry names, and that the table's links reach entries: since VERIFY-318, which found two entries that named none of the headers their SAFE blocks use, and a block Clang refuses at C99 with `-Wpedantic`, now built as C11, as its note says; and since VERIFY-352 that its table by need, "What do you need?", names every public header, each at its path, with names the header has, and that each case it sends to is there; that each example in a header compiles and gives what the header says it gives: since VERIFY-387, which found one that did not compile and five that gave no value |
| `finite-math` | the runner's GCC 13.3 and Clang 18.1: each public header compiled alone at `-std=c99 -Wall -Wextra -Wpedantic -Werror`, under `-ffinite-math-only`, `-ffast-math` and `-Ofast`, with and without `CANON_ALLOW_FINITE_MATH` | that `compare.h` and `random.h`, whose NaN and infinity checks finite math folds away, refuse it with their `#error`, as does every header that includes them, and that the macro lets every header build (VERIFY-110) |
| `freestanding` | the runner's GCC 13.3 and Clang 18.1, at x86-64 and i386: each public header compiled alone with `-ffreestanding`, the compiler's own headers alone and `CANON_FREESTANDING`, at `-std=c99 -Wall -Wextra -Wpedantic -Werror`; each that compiles, every function of its unit kept, at `-O0` and `-O2`; each other compiled hosted; and `contract.h`'s stop, run | which headers a build without a C library can use, 77 of 88 (38 at VERIFY-177), and that they call nothing but `memcpy`, `memmove`, `memset`, `memcmp`, `strlen` and the compiler's helpers pinned; which C library header refuses each other, or its own `#error`, and what its code calls of the C library; that a failed contract stops at `__builtin_trap()`, or in a loop, with no handler or after one that returns (VERIFY-177, VERIFY-178, `tools/freestanding/pins.txt`) |
| `lifetime-debug`, `lifetime-token-concurrency` | `CANON_LIFETIME_DEBUG`; the atomic levels, with ThreadSanitizer | the lifetime plumbing and the token generation, by tests |

### Call-order rules (Aorai)

A contract speaks of one call. Some of the library's rules are about the
order of calls, and its documentation states them where no contract can.
Three are written as automata for Frama-C's Aorai (`tools/aorai/`,
VERIFY-085):

| rule | stated in |
|------|-----------|
| an iteration does not go on after the map changed | `data/hashmap/hashmap.h` |
| a view is not read after `stringbuf_close`, until the buffer is initialised again and a view taken from it | `data/stringbuf.h` |
| the same of `bitset_close` | `data/bitset.h` |

Aorai instruments a program with an automaton, and Eva says whether the
program keeps the rule. The job `aorai` of `14 · Eva` checks the three
programs of `tools/eva/programs/` that use the rules' functions, and eight
of `tools/aorai/programs/`, each written to keep one rule or to break it in
one way: 11 cases, of which six keep their rule and five break it, each
at the call it marks refused and nowhere else. A case not as
`tools/aorai/aorai.py`'s `CASES` says fails the job. The job also compiles
and runs the eight programs, then with `CANON_LIFETIME_DEBUG`: built so, a
program that breaks a views rule stops at the read; no run-time check sees
the iteration rule.

What it does not claim:

- **Objects.** An automaton knows calls, not objects: it reads a program's
  maps as one map, its iterators as one, its buffers and its views as one.
  For a program that keeps one of each at a time it is the rule;
  `tools/aorai/README.md` gives the cases where it is not.
- **Every program.** The rules are checked of these programs. A program of
  your own needs Aorai and Eva run on it, as `docs/using-eva.md` runs Eva.
- **`core/region.h`.** Aorai stops at a call through a function pointer
  without a `calls` clause, which `region_end`'s hooks are; no rule of
  region.h is written.
- **WP.** WP is not part of the check. VERIFY-085's probe measured it: on
  the hashmap programs, which pass a `u64[64]` as 512 bytes, `bytes_from`'s
  precondition is false in WP's typed model, and WP, which takes a call's
  precondition as a hypothesis after the call, proves anything after it.
  With the buffer declared as bytes, WP leaves unproved the call the rule
  refuses, as Eva refutes it, and proves Aorai's other properties but one:
  a call the rule allows, in a loop whose invariants Aorai writes of the
  state alone. A WP check would need the programs annotated.

### Cross-cutting rules (MetAcsl)

A contract speaks of one function. Some of the library's rules speak of
all of them, and its documentation states them where no contract can. Two
are written as meta-properties for Frama-C's MetAcsl (`tools/metacsl/`,
VERIFY-086), which writes a rule as a check at each point of each
function where it must hold:

| rule | checked at | stated in |
|------|------------|-----------|
| the contract handler, the library's only global mutable object, is written by `contract_set_handler` alone | each write of every other function, and each of their returns | `core/primitives/contract.h` |
| `malloc`, `calloc`, `realloc` and `free` are called by `mem_alloc` and `mem_free` alone, and those wrappers by `mem_alloc_array_checked` and vec's heap constructor and destructor alone | each call | the README's note on `malloc` / `free`; `data/vec/vec.h` |

`tools/metacsl/README.md` gives each rule's meta-properties and checks.

`15 · MetAcsl` runs MetAcsl on each of the 28 proof units, and WP proves
the checks at the unit's model, 3680 at the run of VERIFY-422's push, all but
103. Each of the 103 is in a function that `tools/metacsl/pins.txt` names, with why. A
function not proved and not pinned, or pinned and proved, fails the
workflow, as does a unit whose run gives no result.

What it does not claim:

- **Calls through a pointer the caller passed.** WP cannot know what the
  function pointed to does, and 102 of the pinned functions call one:
  `region_end` the cleanup hooks registered on the region, which may be
  `free`; option's and result's combinators and vec_fmt's
  `vec_<T>_to_stringbuf_cb` the function they are given, which may call
  `contract_set_handler`. The library's own code passes neither; yours
  may. At such a call, MetAcsl's check of writes takes the callee to
  write nothing.
- **fill in the vec unit.** That unit is preprocessed without `-CC`, and
  the loop of `vec_<T>_fill`, inside vec's macro, loses its annotations
  there: WP cannot bound what the loop writes, and does not prove that
  fill keeps the handler. The stack unit, preprocessed with `-CC`, proves
  it.
- **Every function of the library.** The rules are checked of the 28
  units, at the types each instantiates, in the proof configuration
  (`-DCANON_NO_REQUIRE -DNDEBUG`). `util/str/` and `data/convenience/`,
  which allocate, are not proof units.
- **A broken rule, before VERIFY-250.** No unit breaks a rule. Since
  VERIFY-250, two programs do, on purpose (`tools/metacsl/breakers/`): a
  write of the handler, its setter called, `malloc` and `free` called, and
  `mem_alloc` and `mem_free` called where the rules forbid them. WP left
  each break unproved. But the script knew a rule's check by the names its
  text gives, and MetAcsl writes the check at a break without them: three
  of the five were not counted, and a break in a unit would have passed
  the same way (none does: in each run, WP's goals not proved were the
  checks counted). Since VERIFY-251 a run checks a rule alone, a check
  that names none of its rule's names and that WP did not prove is
  counted as its rule's, and a goal WP did not prove that no check
  counted accounts for is reported. VERIFY-251's run counted all five
  breaks, each refused, and found no unit with a nameless check or a goal
  unaccounted for; since VERIFY-252 a break not refused, or a goal
  unaccounted for, fails `15`.
- **Proofs without hypotheses.** A check "Partially proven" is proved
  with properties of its unit that the run does not prove, its loop
  invariants and its callees' contracts, which the unit's proof job
  proves.
- **diag's stdio calls.** diag's own writes are checked; not those of its
  calls of `snprintf` and `fprintf`, which VERIFY-017's trusted axioms say
  write the buffer each is given.

### Past `memcmp`'s call

WP proves a call's precondition at the call and takes it as a hypothesis
after it. Where the precondition is false in WP's model, WP proves every
goal after the call, and proves it of nothing: hypotheses that contradict
each other prove anything. VERIFY-087 looked for such points in the 27
units with WP's smoke tests, which try to prove `\false` at each
function's entry, after each call, at each loop and in code WP does not
find reachable; where a prover proves it, WP's hypotheses there
contradict each other. It found them past a call in twelve functions.
Three called `memset`, and one `memcpy` too, on a local object whose
bytes WP's typed model does not count: it counts an object in cells of
its type (a `Diag` at x86_64: 1288 bytes, 1057 cells). They are
`array_<T>_<N>_zero`, `array_<T>_<N>_from_ptr` and `diag_init`, and
store values of their types since VERIFY-087's run 2. Nine call
`memcmp`, and still do:

| functions | header |
|-----------|--------|
| `str_equal`, `bytes_equal`, `str_starts_with`, `str_ends_with` | `core/slice.h` |
| `mem_compare`, `mem_equal`, `mem_equal_bytes` | `core/memory.h` |
| `borrowed_bytes_eq` | `semantics/borrow.h` |
| `array_<T>_<N>_equal` | `data/array.h` |

Frama-C's contract of `memcmp` requires that no byte compared holds a
dangling address, `non_escaping(s, n)`. WP does not implement
`\dangling`, and compiles the predicate as `n <= 0` (VERIFY-039 G13).
Each of the nine calls `memcmp` with a length that is not 0: each returns
before the call when its length is 0, and an array's is its size. So in
WP's model the precondition is false at the call: WP leaves it unproved,
in every unit that includes the function, where it is filed by name
(VERIFY-008 Category 3, as VERIFY-039 G13 restated it), and after the
call it contradicts the length. (VERIFY-087 did not isolate this cause
from the rest of `memcmp`'s contract, whose other preconditions WP
proves.) Each of the nine requires the same of
its caller on the path that compares, in its own `\dangling`
precondition, and that one contradicts nothing.

What WP proves of these functions, then, it proves on the paths that do
not reach `memcmp`: a null operand, operands that differ in length or a
prefix longer than its string, an operand compared with itself, a length
0. On the path through the call it proves nothing:

- **The result.** Each of the nine contracts states it, seven of them since
  VERIFY-396: yes if and only if the bytes are the same,
  `array_<T>_<N>_equal`'s in `memcmp`'s own terms. On that path WP's proof of
  each is of nothing. What shows that the answer is right is CBMC, which checks
  each of the nine against a comparison byte by byte, on small ranges
  (`tools/cbmc/slice.c`, `memory.c`, `borrow.c`, `array.c`), with its own
  model of `memcmp`; and the tests, with the C library's:
  `test/core/slice_test.c`, `test/core/memory_test.c`,
  `test/semantics/borrow_test.c`, `test/data/array_test.c`.
- **The code after the call**, in these nine functions: any run-time
  check there, and any postcondition a contract adds for that path, would
  be proved of nothing too.

The nine keep `memcmp` by the author's decision at VERIFY-087, which
offered a loop over the bytes in its place. The smoke tests fail in
other places too, branches no execution reaches: an overflow branch after
a `checked_mul` that cannot overflow, `option_<T>_expect`'s call of the
handler its precondition rules out, and others VERIFY-087's run 1 lists.
There WP proves of nothing, as it should.

### WP's smoke tests, on each push

Since VERIFY-088, `16 · Smoke tests` runs WP's smoke tests on each proof
unit a push can affect (`tools/smoke/`), with the unit's options as its
proof job runs it, and fails the push if the smoke tests that fail are
not the unit's pins, by name without the statement number and by count.
The pins are 234 failures in 19 units, of the two kinds above: the nine
functions that call `memcmp`, at the call and in the code after it, in
every unit that includes them; and branches no execution reaches. A new
point where WP's hypotheses contradict each other, past a call whose
precondition WP's model makes false or under a contract that contradicts
itself, adds a failure and fails the push; so does a pinned failure that
stops failing, until its pin goes. Qed, WP's simplifier, proves the
`\false` of each of the 234 in at most 0.02 s (VERIFY-088 run 2): none
waits on a prover's time limit.

**Not claimed.** A smoke test that passes is a test, not a proof that its
point is reachable: a contradiction no prover finds in the 2 s a smoke
test has is not seen. A failure that appears where another of the same
name disappears, in the same function's code or at a call of the same
function anywhere in the unit, leaves the count as it was. The check runs
on the pushes to master that can affect a unit, and on demand; not on
pull requests.

### CBMC and CPAchecker, side by side

`18 · CBMC` and `19 · CPAchecker` run the same harnesses of `core/`,
`tools/cbmc/`'s, one for each function of the thirteen headers below, but for Visual C++'s
loop in `lifetime.h`, and the two can read as two tools over the same ground. They are
not (VERIFY-253): CPAchecker checks less of each run than CBMC does, on the same
inputs, and holds a part of the runs.

**What each checks.**

| | CBMC 5.95.1 (`tools/cbmc/cbmc.py`) | CPAchecker 4.3 (`tools/cpachecker/cpachecker.py`) |
|-|------------------------------------|---------------------------------------------------|
| how | bounded model checking: every loop unwound, each claim decided by MiniSat, its SAT solver, or by Z3 for seven runs | the analyses its default configuration chooses, side by side, value analysis, predicate abstraction, k-induction and interpolation among them; for `slice.h` and `memory.h`, its predicate analysis; no loop unwound to a bound |
| on which inputs | each harness's: every value its nondeterministic arguments take under the `requires` it assumes, within the sizes it fixes (below) | the same harnesses, through `tools/cpachecker/shim.h`, under the same assumptions: the same inputs |
| loops | unwound 65 times, and checked to need no more (`--unwinding-assertions`): a loop that could run longer on an input the harness gives fails the run, so that "verified" covers every input the harness gives, not a sample of them | taken for any number of iterations; but no loop of these harnesses runs past CBMC's 65 unwindings, as CBMC's checks show: its verdict covers no input CBMC's does not |
| what | the harness's claims; and on every run, CBMC's checks of out-of-bounds accesses, invalid pointers, signed overflow, undefined shifts and division by zero, for `ptr.h` of pointer arithmetic too | the harness's claims, against its specification "Assertion", in one run; signed overflow, under its own analysis for it, in another; not out-of-bounds accesses, invalid pointers, undefined shifts or division by zero |
| `lifetime.h`'s counter | any value (`--nondet-static`) | its initializer, 1 |
| a run's time | 600 s | 900 s of CPU, SV-COMP's; `harness_bits_popcount`, `harness_pool_reset_secure`, `harness_region_attach_arena` on `ndebug` and `no_parent` and `harness_region_register` on `strict` 1800 s; `harness_pool_reset_secure` on `release` 3000 s |
| what holds | each run verified, and each control refuted, on each path, but as (g) says | each run TRUE, and each control FALSE at its claim, but as the table below says |

**The inputs**, the same for both tools; each harness file says how:

| header | the harnesses' inputs |
|--------|-----------------------|
| `bits.h`, `checked.h` | every value of the arguments, a bit or byte position any |
| `compare.h` | every pair of values, NaNs and -0.0 among them |
| `ptr.h` | every integer; an alignment 2^s for any s below 64; a pointer `NULL`, or into one object of any size below 2^56 bytes, at any offset its `requires` allow |
| `contract.h` | every handler and every argument |
| `lifetime.h` | two calls in a row; the counter as above |
| `memory.h` | ranges in objects of 16 bytes, at any offsets and of any lengths that fit, in one object or two, `mem_swap_buf`'s in objects of 8; `mem_swap`'s buffer 8 bytes, so that it swaps in both its ways; an allocation's size any |
| `arena.h` | any arena its invariant allows, a capacity from 1 to `CANON_ARENA_MAX_SIZE`, its buffer at any address modulo 16; `arena_reset_secure`'s in an object of 32 bytes |
| `pool.h` | `pool_init`'s: sizes up to 512 bytes and counts up to 32, and either above `CANON_ARENA_MAX_SIZE`; the others': any pool of up to 32 slots of up to 512 bytes, `pool_reset_secure`'s arena in an object of 80 bytes |
| `region.h` | any Region its invariant allows, with up to `REGION_MAX_CLEANUP` hooks, 8, each slot empty or one of two hooks, and for `region_end` one of them a hook that registers another |
| `slice.h` | views into objects of 16 bytes or 8 elements, at any offset, of any length that fits; a view a function only computes with, any length its contract allows |
| `ownership.h` | `NULL`, or a pointer into an object of 8 elements, one past its end included |

Where a harness fixes a size, neither tool says anything of a larger one:
a copy of 17 bytes, a pool of 33 slots, a Region with more than 8 hooks,
which a build may allow. There the proofs, for every size but their
unproved goals, and the tests hold.

**Unit by unit, path by path.** A run is a harness on a path. "Verified"
is CBMC's verdict; TRUE is CPAchecker's, held: a run held TRUE that is not
fails `19`. "Not run" is a run the runner skips, as a record measured;
"set aside", one held FALSE at its claim, CPAchecker's false report;
"measured", runs reported that hold nothing. The letters give the reasons,
below.

<!-- trace.py: side -->

| header | path | runs | CBMC | CPAchecker: claims | CPAchecker: signed overflow |
|:--|:--|--:|:--|:--|:--|
| `bits.h` | `fallback` | 18 | 18 verified | 18 TRUE | 18 TRUE |
|  | `builtins` | 18 | 18 verified | 11 TRUE; 7 set aside (c) | 18 TRUE |
| `checked.h` | `fallback` | 35 | 31 verified, 1 with Z3; 4 not run (g) | 31 TRUE; 4 not run (b) | 31 TRUE; 4 not run (b) |
|  | `builtins` | 35 | 33 verified, 3 with Z3; 2 not run (g) | 30 TRUE; 5 not run (b) | 30 TRUE; 5 not run (b) |
| `saturating.h` | `portable` | 30 | 26 verified, 3 with Z3; 4 not run (g) | 25 TRUE; 5 not run (b) | 28 TRUE; 2 not run (b) |
| `compare.h` | `portable` | 24 | 24 verified | 24 TRUE | 24 TRUE |
| `ptr.h` | `portable` | 21 | 21 verified, 2 with Z3; 1 property set aside (g) | 21 TRUE | 21 TRUE |
| `contract.h` | `hosted` | 3 | 3 verified | 3 TRUE | 1 TRUE; 2 not run (b) |
|  | `freestanding` | 2 | 2 verified | 2 TRUE | 1 TRUE; 1 not run (b) |
| `lifetime.h` | `c11` | 1 | 1 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `gnu` | 1 | 1 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `plain` | 1 | 1 verified | 1 TRUE, the counter at 1 (f) | 1 TRUE |
| `memory.h` | `hosted` | 27 | 27 verified, 1 with Z3 | predicate analysis (e): 6 TRUE; 13 not run (b); 5 set aside (c); 3 not run (d) | 24 TRUE; 3 not run (d) |
| `arena.h` | `release` | 22 | 22 verified | 16 TRUE; 6 not run (b) | 20 TRUE; 2 not run (b) |
|  | `debug` | 23 | 23 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 23 | not a path of CBMC's (a) | 17 TRUE; 6 not run (b) | 21 TRUE; 2 not run (b) |
| `pool.h` | `release` | 21 | 21 verified | 17 TRUE; 4 not run (b) | 20 TRUE; 1 not run (b) |
|  | `debug` | 21 | 21 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 21 | not a path of CBMC's (a) | 17 TRUE; 4 not run (b) | 20 TRUE; 1 not run (b) |
| `region.h` | `default` | 12 | 12 verified | 1 TRUE; 11 not run (b) | 12 TRUE |
|  | `ndebug` | 12 | 12 verified | 4 TRUE; 8 not run (b) | 12 TRUE |
|  | `strict` | 12 | 12 verified | 2 TRUE; 10 not run (b) | 12 TRUE |
|  | `no_parent` | 11 | 11 verified | 3 TRUE; 8 not run (b) | 11 TRUE |
|  | `debug` | 12 | 12 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 12 | not a path of CBMC's (a) | 1 TRUE; 11 not run (b) | 12 TRUE |
| `slice.h` | `default` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 5 not run (b); 2 set aside (c) | 41 TRUE |
|  | `ndebug` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 5 not run (b); 2 set aside (c) | 41 TRUE |
|  | `odd` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 7 not run (b) | 41 TRUE |
| `ownership.h` | `default` | 8 | 8 verified | 8 TRUE | 8 TRUE |
|  | `no_require` | 8 | 8 verified | 8 TRUE | 8 TRUE |
| **CBMC's 27 paths of these** |  | **501** | **491 verified; 10 not run** | **333 TRUE** | **423 TRUE** |
| **CPAchecker's 3 more** |  | **56** |  | **35 TRUE** | **53 TRUE** |

So CPAchecker holds 333 of the 491 runs that CBMC verifies of these headers.
There two tools built apart vouch for a claim. The other 158 rest on CBMC
alone: 58 on the paths where CPAchecker stops at GCC's atomics (a), 81 that it
does not decide within its limits (b), 16 that it reports FALSE where CBMC
verifies them (c), and 3 whose claims are written in CBMC's own words (d). Its
other analysis holds 423 of the 491 free of signed overflow.

<!-- trace.py: end -->

Each unit's control, a false claim, CBMC refutes on each path; CPAchecker
holds it FALSE at its claim on each path it holds, `lifetime.h`'s on
`plain` since VERIFY-384 (f). Where it only measures, it gives none, or,
under its default configuration, TRUE for `slice.h`'s and UNKNOWN for
`memory.h`'s (e).

**Why, by letter.**

- **(a) GCC's atomics.** On `lifetime.h`'s `c11` and `gnu` paths, and on
  the `debug` paths of `arena.h`, `pool.h` and `region.h`, `lifetime.h`'s
  counter is GCC's `__atomic_fetch_add`, to which C11's atomics expand
  under GCC too, and CPAchecker 4.3 stops there with an exception, without
  a verdict (VERIFY-240 to VERIFY-242): those paths stay measured.
  `debug_plain` is `debug` with the counter's plain level,
  `-DCANON_LIFETIME_NO_ATOMICS`, so that CPAchecker reaches the debug
  code: a path CBMC does not take, which differs from `debug` in that
  counter alone, whose plain level CBMC checks on `lifetime.h`'s `plain`
  (VERIFY-243).
- **(b) Not decided.** A run CPAchecker left UNKNOWN at 900 s of CPU (three
  of `region.h`'s at 1800 s, VERIFY-386), or
  without a verdict, or ended sooner as an incomplete analysis, is not
  run; nor is one of `region.h`'s that two runs on the same input left
  UNKNOWN, or found TRUE past 600 s in one. In the claims check:
  `checked.h`'s 64-bit multiplications, checked against a 128-bit
  product, four on the fallback, which CBMC leaves undecided too, and
  five through `__builtin_mul_overflow`, three of which CBMC decides with
  Z3 (VERIFY-231, VERIFY-235, VERIFY-399); all six of `arena.h`'s allocation
  functions, and `pool.h`'s `pool_init`, its two zeroing allocations and
  `pool_get_const` (VERIFY-242, VERIFY-243); all but one to four of
  `region.h`'s on each path, `region_begin` and `region_end` on every one
  (VERIFY-245 to VERIFY-247); and under the predicate analysis, `slice.h`'s
  `bytes_equal`, `str_equal`, `str_starts_with`, `str_ends_with` and
  `str_from_cstr`, on `odd` its two element accesses too, and thirteen of
  `memory.h`'s (VERIFY-247). In the signed-overflow check: of those,
  `checked.h`'s, `arena.h`'s two zeroing allocations and
  `pool_get_const`; and `contract.h`'s runs that end in the handler or in
  `abort()`, incomplete analyses within about 2 s (VERIFY-240,
  VERIFY-241). `cpachecker.py`'s `UNDECIDED`, `CLAIMS_UNDECIDED`,
  `UNDECIDED_UNDER` and `OVERFLOW_UNDECIDED` name each run, with its
  record.
- **(c) False reports, set aside.** CPAchecker reports FALSE where CBMC
  verifies the claim: `bits.h`'s seven through `__builtin_clzll`,
  `__builtin_ctzll` and `__builtin_bswap16` to `64` (VERIFY-235,
  VERIFY-236); under the predicate analysis, `slice.h`'s
  `slice_elem_get` and `slice_elem_get_unchecked` on `default` and
  `ndebug`, which compare a copied element's bytes with its source's, and
  `memory.h`'s `mem_copy`, `mem_move`, `mem_swap`, `mem_swap_buf` and
  `mem_move_bytes`, which compare bytes `memcpy` or `memmove` wrote
  (VERIFY-244 to VERIFY-247). Each is run and held FALSE at its claim: one
  CPAchecker stops reporting fails its run until its entry, in
  `SET_ASIDE` or `SET_ASIDE_UNDER`, goes.
- **(d) CBMC's own primitives.** `memory.h`'s `mem_alloc`, `mem_free` and
  `mem_alloc_array_checked` state their claims with CBMC's primitives, an
  object's size, an offset in it, the same object, a leak, which SV-COMP
  has no counterpart for: CPAchecker does not run them (VERIFY-242).
  `memory.h`'s allocations, its freeing and `malloc` failing as it may are
  CBMC's alone.
- **(e) Another configuration.** For `slice.h` and `memory.h`,
  CPAchecker's default configuration selects a value analysis that takes
  the object `malloc` gives for an unknown value: there `slice.h`'s
  control is TRUE, a counterexample CBMC finds missed, and `memory.h`'s
  UNKNOWN (VERIFY-243). Under the default their runs stay measured; their
  claims are held under the predicate analysis, told to handle `memcpy`,
  `memmove` and `memset` (VERIFY-244 to VERIFY-247).
- **(f) The counter's start.** On `plain`, CPAchecker's TRUE is for the
  counter at its initializer, 1, and CBMC's for any value. `lifetime.h`'s
  control was left out there until VERIFY-384: its claim was false for a
  counter CBMC's start allows and held from 1 (VERIFY-241). The one it makes
  since, that two calls give one id, is false from 1 too.
- **(g) What CBMC leaves.** Six runs no solver tried decides within
  minutes, `checked_mul` and `checked_mul_u64` on the fallback and
  `checked_mul_isize` and `checked_mul_i64` on both paths, are not run
  (VERIFY-215, VERIFY-399). One
  property is set aside strictly, `ptr_diff.overflow.1`: CBMC 5.95.1
  reports every negative pointer difference as a signed overflow
  (VERIFY-217). CPAchecker's signed-overflow check holds
  `harness_ptr_diff` TRUE; what it checks of a pointer difference is not
  measured here. A function a path leaves out, as its header's `#if`
  does, has no run there in either tool (`ABSENT`).

**What neither covers.**

- **Larger sizes** than a harness fixes (above).
- **More than one thread.** Both tools run one;
  `lifetime-token-concurrency` tests `lifetime.h`'s atomics across threads.
- **MSVC's loop**, `canon_lifetime_inc64_cas_`, which no GCC build
  reaches; the Win32 job's `lifetime_test` runs it (VERIFY-218).
- **Ten multiplications of 64 bits**: `checked_mul`, `checked_mul_u64`,
  `checked_mul_isize` and `checked_mul_i64` on the fallback, the last two
  on the builtins, and `saturating_mul_u64`, `saturating_mul_usize`,
  `saturating_mul_i64` and `saturating_mul_isize`: neither tool decides them;
  WP and the tests hold them.
- **A second check of memory safety, shifts and division by zero**: of
  the two, CBMC alone checks them. WP's run-time-error goals check them in
  the proof configuration ("What "no run-time error" covers", above).
- **Most of the layers above `core/`**, by CPAchecker: it holds the claims of five of
  their units, and of more that no sum passes its type. What the two do there:

**Beside the thirteen.** CBMC verifies each run but those marked. CPAchecker's column of claims
counts the functions whose claims it holds; its column of sums, those that it holds free of
signed overflow.

<!-- trace.py: beyond -->

| harnesses | of | functions | paths | CBMC: verified | CPAchecker: claims | CPAchecker: signed overflow |
|:--|:--|--:|--:|--:|--:|--:|
| `vec.c` | `data/vec/vec.h` | 6 | 2 | 12 | — | — |
| `option.c` | `semantics/option/option.h` | 6 | 1 | 6 | 6 | 6 |
| `result.c` | `semantics/result/result.h` | 5 | 1 | 5 | 5 | 5 |
| `bitset.c` | `data/bitset.h` | 18 | 2 | 36 | — | 18 |
| `hashmap.c` | `data/hashmap/hashmap_impl.h` | 1 | 1 | 1 | 1 | 1 |
| `hashmap_typed.c` | `data/hashmap/hashmap.h` | 16 | 1 | 16 | — | — |
| `pq_order.c` | `data/priority_queue.h` | 9 | 1 | 9 | — | — |
| `array.c` | `data/array.h` | 5 | 2 | 10 | 4 | 5 |
| `borrow.c` | `semantics/borrow.h` | 3 | 1 | 3 | — | 3 |
| `vec_fmt.c` | `data/vec/vec_fmt.h` | 1 | 1 | 1 | — | 1 |
| `priority_queue.c` | `data/priority_queue.h` | 1 | 1 | 1 | 1 | 1 |
| `vec_slice.c` | `data/vec/vec.h` | 1 | 1 | 1 | — | 1 |
| `pq_typed.c` | `data/priority_queue.h` | 6 | 1 | 6 | — | 6 |
| `algo.c` | `algo/` | 21 | 1 | 21 | — | 21 |
| `algo_typed.c` | `algo/` | 19 | 1 | 19 | — | 19 |
| `dynvec.c` | `data/convenience/dynvec.h` | 24 | 3 | 72 | — | — |
| `smallvec.c` | `data/convenience/smallvec.h` | 24 | 3 | 72 | — | — |
| `dynstring.c` | `data/convenience/dynstring.h` | 23 | 3 | 69 | — | — |
| `crc.c` | `util/crc.h` | 31 | 2 | 62 | — | 31 |
| `file.c` | `util/file.h` | 7 | 2 | 14 | — | 3 |
| `intern.c` | `util/str/intern.h` | 8 | 2 | 16 | — | 8 |
| `log.c` | `util/log/log.h` | 5 | 2 | 10 | — | — |
| `parse.c` | `util/parse.h` | 7 | 2 | 14 | 7 | 3 |
| `random.c` | `util/random.h` | 8 | 2 | 16 | 5 | 8 |
| `stopwatch.c` | `util/stopwatch.h` | 7 | 2 | 14 | 5 | 7 |
| `str.c` | `util/str/str.h` | 13 | 2 | 26 | — | 13 |
| `str_join.c` | `util/str/str_join.h` | 3 | 2 | 6 | — | 3 |
| `str_split.c` | `util/str/str_split.h` | 5 | 2 | 10 | — | 5 |
| `str_view.c` | `util/str/str_view.h` | 5 | 2 | 10 | — | 4 |

<!-- trace.py: end -->

### Tools that are themselves verified

A few tools come with a machine-checked proof of their own soundness, or
with a proved checker that validates each of their results. The project
uses one, and would move to more if they became usable on its code:
maintained, under a licence that allows the library's uses, and covering
the C it is written in.

- **CompCert**, a compiler proved in Coq to preserve the meaning of the C it
  accepts. The `compcert` job builds and runs the tests with it, as
  information: its result blocks nothing, and the configurations it builds
  are not the proved one (issue #12 lists the differences).
- **Eva**, Frama-C's analyzer by abstract interpretation, is designed to be
  sound but is not itself proved, as WP is not. It needs a whole program,
  starting from a `main()`, so the proof jobs, whose units are headers, do
  not run it (`proofs-core.yml` says why). VERIFY-039's G13 and G17 probes
  ran it on small programs that call the library's functions, and it found
  real gaps there: memcmp's precondition on dangling bytes (G13) and a
  `strlen` on any pointer (G17). A program that uses the library has a
  `main()`, so Eva can analyse it through the library's own code, at a
  machine model of the user's choosing. Since VERIFY-066, `14 · Eva` runs
  it on a program for each unit (`tools/eva/programs/`), at the ten
  machine models of the proofs: every program reaches its end, none with
  an invalid call, and each program's result is pinned, every property
  Eva leaves open argued (`tools/eva/README.md`, "Pins"). To run it on
  your own program: `docs/using-eva.md`.
- **Verasco**, **SparrowBerry** and **foundational verification** (issue
  #12) are not usable on this code today, and Verasco has no port to a
  recent CompCert and no successor: `docs/for-future.md` says what each
  is, and why it waits.

Issue #12, foundational verification, records what it would take to check
the trusted base above against a formal semantics of C.

## The headers, one by one

For each proof unit, a table of what CI holds today, then what its contracts say
and what they leave out. A goal is left where no prover finds its proof in time;
each has a name, a pin and an argument that it is true. WP proves again, in each
unit, the functions of every header that the unit includes. So what `memory.h`
leaves is left once more in `arena.h`'s unit, and is counted there, but argued
once. "Of its own" are the goals of the header's own functions.

Every contract says what a function may write, and WP proves with each that the
call ends, reads and writes only what it may, and has none of the run-time errors
listed above. What follows is what they say beyond that.

### To run a proof yourself

With Frama-C 29, and the three provers made known to Why3
(`.github/actions/framac-setup/action.yml` shows how):

```bash
frama-c -wp -wp-rte -wp-split -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 -wp-timeout 120 \
  -cpp-extra-args="-I core/primitives -I core -I semantics -I data -I . \
    -DCANON_NO_REQUIRE -DNDEBUG" \
  core/slice.h
```

Put the file, the memory model and the options that the unit's table names.
`-CC` goes before the others in `-cpp-extra-args`. `lifetime.h` needs
`-DCANON_LIFETIME_DEBUG -DCANON_LIFETIME_NO_ATOMICS` there too. The run ends with
`Proved goals:`, and the two numbers of the table. Each CI job uploads what its
run said of every goal (`wp-proof-…`, among the run's artifacts).

### `core/primitives/checked.h`

<!-- trace.py: unit frama-c-checked -->

|  |  |
|:--|:--|
| 35 functions | `checked_add`, `checked_add_i64`, `checked_add_isize`, `checked_add_u16`, `checked_add_u32`, `checked_add_u64`, `checked_add_u8`, `checked_div`, `checked_div_i64`, `checked_div_isize`, `checked_div_u16`, `checked_div_u32`, `checked_div_u64`, `checked_div_u8`, `checked_mod`, `checked_mod_i64`, `checked_mod_isize`, `checked_mod_u16`, `checked_mod_u32`, `checked_mod_u64`, `checked_mod_u8`, `checked_mul`, `checked_mul_i64`, `checked_mul_isize`, `checked_mul_u16`, `checked_mul_u32`, `checked_mul_u64`, `checked_mul_u8`, `checked_sub`, `checked_sub_i64`, `checked_sub_isize`, `checked_sub_u16`, `checked_sub_u32`, `checked_sub_u64`, `checked_sub_u8` |
| proved | **768 of 768 goals** (100.00%), by `frama-c-checked` in `4`, from `core/primitives/checked.h` with the memory model Typed |
| left | none |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 92 of 92; `callsite_cover` |
| checked by CBMC | 33 functions |
| and by CPAchecker | claims of 31 |
| in Eva's programs | `checked` |
| smoke tests that fail | none |

<!-- trace.py: end -->

**Its contracts say**, for every input, whether the exact result fits the type;
if it does, `*result` holds it. For a division or a remainder they say where C
leaves it undefined: by zero, and the least number by -1.

**The code that is proved** is the portable one. GCC and Clang take their own
`__builtin_*_overflow` where a macro does not forbid it, so CBMC checks each
function on both, against a product or a sum in a type twice as wide. Of the
products of 64 bits it decides `checked_mul` and `checked_mul_u64` on GCC's code alone,
and `checked_mul_isize` and `checked_mul_i64` on neither, in minutes, and no solver
tried does: WP and the tests hold those. On
MicroBlaze `checked_mod_i64` divides without the signs, for GCC's own remainder of
two `long long` is wrong there (VERIFY-404).

### `core/primitives/saturating.h`

<!-- trace.py: unit frama-c-saturating -->

|  |  |
|:--|:--|
| 30 functions | `saturating_add_i16`, `saturating_add_i32`, `saturating_add_i64`, `saturating_add_i8`, `saturating_add_isize`, `saturating_add_u16`, `saturating_add_u32`, `saturating_add_u64`, `saturating_add_u8`, `saturating_add_usize`, `saturating_mul_i16`, `saturating_mul_i32`, `saturating_mul_i64`, `saturating_mul_i8`, `saturating_mul_isize`, `saturating_mul_u16`, `saturating_mul_u32`, `saturating_mul_u64`, `saturating_mul_u8`, `saturating_mul_usize`, `saturating_sub_i16`, `saturating_sub_i32`, `saturating_sub_i64`, `saturating_sub_i8`, `saturating_sub_isize`, `saturating_sub_u16`, `saturating_sub_u32`, `saturating_sub_u64`, `saturating_sub_u8`, `saturating_sub_usize` |
| proved | **963 of 963 goals** (100.00%), by `frama-c-saturating` in `4`, from `core/primitives/saturating.h` with the memory model Typed |
| left | none |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 190 of 190 |
| checked by CBMC | 26 functions |
| and by CPAchecker | claims of 25, sums of 28 |
| in Eva's programs | `saturating` |
| smoke tests that fail | none |

<!-- trace.py: end -->

**Its contracts say**, for every input, the exact result where it fits, and else
the bound of the type that it passed.

It has no builtin: the code proved is the code that every compiler builds. It is
not part of `checked.h` because sixteen other units include that one, and each would
prove these thirty functions again.

**CBMC** checks 26 of the thirty for every input. The four products of 64 bits no
solver decided in ten minutes; WP and the tests hold them. Where a pointer has 32
or 16 bits two of them are computed twice as wide; these forms were checked once,
by hand, with CBMC's `--32` and `--16` (VERIFY-314).

**Its test fails at Renesas' RX**, at `-O2` and `-O3`: GCC 13.3 compiles the test's
own reference wrongly, and the pin names the bug (VERIFY-313).

### `core/primitives/bits.h`

<!-- trace.py: unit frama-c-bits -->

|  |  |
|:--|:--|
| 18 functions | `bits_bswap16`, `bits_bswap32`, `bits_bswap64`, `bits_clear`, `bits_clz`, `bits_ctz`, `bits_extract`, `bits_ffs`, `bits_fls`, `bits_insert`, `bits_is_power_of_two`, `bits_next_power_of_two`, `bits_popcount`, `bits_rotl`, `bits_rotr`, `bits_set`, `bits_test`, `bits_toggle` |
| proved | **225 of 244 goals** (92.21%), by `frama-c-bits` in `4`, from `core/primitives/bits.h` with the memory model Typed |
| left | 19: **19 of its own**, below |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 40 of 40 |
| checked by CBMC | 18 functions |
| and by CPAchecker | claims of 18 |
| in Eva's programs | `bits` |
| smoke tests that fail | none |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 7 | `bits_bswap16`, `bits_bswap32`, `bits_bswap64`, `bits_clear`, `bits_insert`, `bits_rotl`, `bits_rotr` | sums, shifts and masks of 32 or 64 bits, stated of unbounded integers. Coq proves those of `bits.h` | VERIFY-039 |
| 7 | `bits_clz` 3, `bits_ctz` 3, `bits_popcount` | the bits that a search has passed are clear, and it holds the rest; and a count made in pairs is the number of the bits. Coq proves it | VERIFY-455 |
| 4 | `bits_next_power_of_two` 4 | the next power of two is a power of two, no less than the value, and the nearest. Coq proves it | VERIFY-039 |
| 1 | `bits_popcount` | a count of bits is 64 at the most. Coq proves it | VERIFY-039 |

<!-- trace.py: end -->

**Its contracts say** the exact result of every function. `bits_popcount`'s is
how many bits are set, as a sum that is written out (`bits_count`). `bits_clz`'s,
`bits_ctz`'s, `bits_ffs`'s and `bits_fls`'s say of a value that is not 0 which bit
they found: one that is set, and none above it, or below. Until VERIFY-455 these five
gave a range and no more, and so did what uses them.

**CBMC** checks what those five count and find, and every other function, for
every input, on GCC's builtins and on the code that WP proves.

**Coq proves every goal** that the provers leave, as WP states them: eleven at
x86-64 and nine other models (`12 · Coq: bits.h and the alignments`, `tools/coq/`,
VERIFY-061), and the loops of the two searches and the count (`tools/coq/exact.py`,
VERIFY-455). So every goal of this header is proved. The units that include it pin them
all the same.

### `core/primitives/compare.h`

<!-- trace.py: unit frama-c-compare -->

|  |  |
|:--|:--|
| 24 functions | `algo_cmp_f32`, `algo_cmp_f32_desc`, `algo_cmp_f64`, `algo_cmp_f64_desc`, `algo_cmp_i16`, `algo_cmp_i16_desc`, `algo_cmp_i32`, `algo_cmp_i32_desc`, `algo_cmp_i64`, `algo_cmp_i64_desc`, `algo_cmp_i8`, `algo_cmp_i8_desc`, `algo_cmp_isize`, `algo_cmp_isize_desc`, `algo_cmp_u16`, `algo_cmp_u16_desc`, `algo_cmp_u32`, `algo_cmp_u32_desc`, `algo_cmp_u64`, `algo_cmp_u64_desc`, `algo_cmp_u8`, `algo_cmp_u8_desc`, `algo_cmp_usize`, `algo_cmp_usize_desc` |
| proved | **268 of 268 goals** (100.00%), by `frama-c-compare` in `4`, from `core/primitives/compare.h` with the memory model Typed+Cast |
| left | none |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 8 of 8 |
| checked by CBMC | 24 functions |
| and by CPAchecker | claims of 24 |
| in Eva's programs | `compare`, `compare_order` |
| smoke tests that fail | none |

<!-- trace.py: end -->

**Its contracts say** the answer of each comparator: below 0 exactly where the
first value comes before the second, above 0 exactly where the second comes before
the first, and the other way round in the descending ones. Of `f32` and `f64` a NaN
comes after every number and equals a NaN; -0.0 equals 0.0. It is -1, 0 or 1, and
`ctx` is not read.

**CBMC** checks the same for every pair of values, and finds a NaN by a test of its
own.

### The order of `compare.h`'s comparators

<!-- trace.py: unit frama-c-compare-order -->

|  |  |
|:--|:--|
| proved | **3156 of 3156 goals** (100.00%), by `frama-c-compare-order` in `4`, from `vmacros/vdrivers/compare_order_verify.h` with the memory model Typed+Cast, `-inline-calls`, `-remove-inlined` |
| left | none |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| smoke tests that fail | 8 |

<!-- trace.py: end -->

`algo_cmp_fn` asks that a comparator be a total order. A contract speaks of one
call, and an order relates two or three. So a driver, written by
`tools/probes/verify-084/gen_order.py`, has three functions for each of the 24
comparators, which call it and assert, for any `a`, `b` and `c` and any `ctx`:

| assertion | states |
|:--|:--|
| `reflexive` | `cmp(a, a) == 0` |
| `antisymmetric` | `cmp(b, a) == -cmp(a, b)` |
| `transitive_lt` | `cmp(a, b) < 0 && cmp(b, c) < 0 ==> cmp(a, c) < 0` |
| `transitive_eq` | `cmp(a, b) == 0 && cmp(b, c) == 0 ==> cmp(a, c) == 0` |

The rest of what a sort needs follows from antisymmetry: that step is argued, not
proved. WP puts the comparators' code in the place of each call (`-inline-calls`),
so that the order is their code's and not their contracts'. Two controls show it
(VERIFY-084): without the inlining none of the 96 assertions is proved, and with it
none of 26 false ones.

Eva checks the assertions at chosen values, NaNs and infinities among them, and so
does E-ACSL as the program runs.

### `core/primitives/ptr.h`

<!-- trace.py: unit frama-c-ptr -->

|  |  |
|:--|:--|
| 21 functions | `align_down`, `align_padding`, `align_up`, `is_aligned`, `is_power_of_two`, `ptr_align_down`, `ptr_align_padding`, `ptr_align_up`, `ptr_diff`, `ptr_elem`, `ptr_elem_const`, `ptr_in_range`, `ptr_is_aligned`, `ptr_is_valid`, `ptr_offset`, `ptr_offset_const`, `ptr_or`, `ptr_or_const`, `ptr_range_in_range`, `ptr_retreat`, `ptr_span` |
| proved | **990 of 998 goals** (99.20%), by `frama-c-ptr` in `4`, from `core/primitives/ptr.h` with the memory model Typed+Cast |
| left | 8: **8 of its own**, below |
| at other machine models | at 11 others in `11`: no goal is left that x86-64 proves |
| conditions covered | 42 of 42 |
| checked by CBMC | 21 functions |
| and by CPAchecker | claims of 21 |
| in Eva's programs | `ptr` |
| smoke tests that fail | none |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 8 | `align_down` 2, `align_padding` 3, `align_up` 2, `is_aligned` | a mask of bits leaves a multiple of a power of two, and which; and the lowest bit of an address, alone, is a power of two. Coq proves it | VERIFY-440 |

<!-- trace.py: end -->

**Its contracts say:**

- of the alignments, which multiple of `align` comes out, for any power of two: rounded
  up, the nearest from the number on; rounded down, the last one up to it; and the
  padding, which makes the number a multiple and is less than `align`;
- of `ptr_offset`, `ptr_retreat` and `ptr_elem`, where the result points. The caller
  sees to it that this is in the same object or one past its end;
- of `ptr_diff` and `ptr_span`, how many bytes lie between two pointers into one object,
  each of which may be one past its end;
- of `ptr_is_aligned`, `ptr_in_range` and `ptr_range_in_range`, the answer, by addresses.

**Coq proves the eight goals** that the provers leave, as WP states them, at x86-64 and
nine other models (`12`, `tools/coq/masks.py`, VERIFY-440): what a mask of bits leaves.
So every goal of this header is proved.

**CBMC** checks each function for every input, with pointers into an object of any
size below 2^56 bytes. It reports every negative `ptr_diff` as an overflow, which C
does not call one; that property alone is set aside (VERIFY-217).

### `core/primitives/lifetime.h`

<!-- trace.py: unit frama-c-lifetime -->

|  |  |
|:--|:--|
| proved | **4 of 4 goals** (100.00%), by `frama-c-lifetime` in `4`, from `core/primitives/lifetime.h` with the memory model Typed |
| left | none |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| smoke tests that fail | none |

<!-- trace.py: end -->

One function, built only with `CANON_LIFETIME_DEBUG`: `canon_lifetime_next_id_`, which
gives an owner its id. Its contract says that this is never `REGION_ID_STATIC`, the id
of what lives for ever: were it that, no borrow would ever be seen to be stale.

**It is proved where the counter is a plain one** (level 4, without atomics). WP
has no model of threads, nor of the atomic operations that other builds take. CBMC
checks three of the four levels with one thread, for every value of the counter: two calls
in a row give two ids. `lifetime-token-concurrency` runs them with many threads
([`thread-safety.md`](thread-safety.md)).

### `core/slice.h`

<!-- trace.py: unit frama-c-slice -->

|  |  |
|:--|:--|
| 27 functions | `bytes_as_const`, `bytes_at`, `bytes_empty`, `bytes_equal`, `bytes_from`, `bytes_is_empty`, `bytes_skip`, `bytes_slice`, `bytes_take`, `cbytes_at`, `cbytes_empty`, `cbytes_from`, `cbytes_is_empty`, `cbytes_skip`, `cbytes_slice`, `cbytes_take`, `str_as_bytes`, `str_empty`, `str_ends_with`, `str_equal`, `str_from`, `str_from_cstr`, `str_is_empty`, `str_skip`, `str_slice`, `str_starts_with`, `str_take` |
| proved | **531 of 539 goals** (98.52%), by `frama-c-slice` in `4`, from `core/slice.h` with the memory model Typed+Cast |
| left | 8: **8 of its own**, below |
| at other machine models | at 11 others in `11` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 72 of 72; `typed_cover`; `algo_typed_cover` |
| checked by CBMC | 41 functions |
| and by CPAchecker | claims of 34, sums of 41 |
| in Eva's programs | `slice` |
| smoke tests that fail | 8 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 8 | `bytes_equal` 2, `str_ends_with` 2, `str_equal` 2, `str_starts_with` 2 | no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller sees to it, and WP does not implement `\dangling` | VERIFY-008 |

<!-- trace.py: end -->

**Its contracts say** what each function gives, whole:

- a view that is cut lies in the one that it was cut from, and is as long as was
  asked, or as there is;
- `bytes_equal`, `str_equal`, `str_starts_with` and `str_ends_with` are true if and only
  if the bytes are the same;
- `str_from_cstr` gives a view as long as `strlen` says; of NULL, the empty view.

A view of nothing, `{NULL, 0}`, is a view, and each function takes it.

**The four comparisons call `memcmp`**, and past that call WP's proof is of nothing
("Past `memcmp`'s call", above). What shows that they are right is CBMC and the
tests.

**The fourteen functions that `DEFINE_SLICE` makes** have their contracts in the
macro's body; `7`'s family `slice` proves them, at `i32`.

**CBMC** checks all 41, on views into objects of up to 16 bytes, at `i32` and at a
struct of three bytes.

### `core/memory.h`

<!-- trace.py: unit frama-c-memory -->

|  |  |
|:--|:--|
| 27 functions | `mem_align`, `mem_align_to`, `mem_alloc`, `mem_alloc_array_checked`, `mem_compare`, `mem_copy`, `mem_copy_bytes`, `mem_equal`, `mem_equal_bytes`, `mem_free`, `mem_get_alignment`, `mem_is_aligned`, `mem_is_all`, `mem_is_power_of_two`, `mem_is_zero`, `mem_is_zero_bytes`, `mem_move`, `mem_move_bytes`, `mem_regions_overlap`, `mem_secure_zero`, `mem_secure_zero_bytes`, `mem_set`, `mem_set_bytes`, `mem_swap`, `mem_swap_buf`, `mem_zero`, `mem_zero_bytes` |
| proved | **2120 of 2147 goals** (98.74%), by `frama-c-memory` in `4`, from `core/memory.h` with the memory model Typed+Cast |
| left | 27: **11 of its own**, below, 8 of `ptr.h`'s, 8 of `slice.h`'s |
| at other machine models | at 11 others in `11`: no goal is left that x86-64 proves |
| conditions covered | 130 of 130 |
| checked by CBMC | 27 functions |
| and by CPAchecker | claims of 9, sums of 27 |
| in Eva's programs | `memory` |
| smoke tests that fail | 14 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `mem_compare` 2, `mem_equal` 2, `mem_equal_bytes` 2 | no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller sees to it, and WP does not implement `\dangling` | VERIFY-008 |
| 3 | `mem_alloc`, `mem_alloc_array_checked`, `mem_free` | what `malloc` gives is new, and may be freed: WP does not read the words that say so, `\fresh` and `\freeable` | VERIFY-008 |
| 2 | `mem_get_alignment` 2 | a mask of bits leaves a multiple of a power of two, and which; and the lowest bit of an address, alone, is a power of two. Coq proves it | VERIFY-440 |

<!-- trace.py: end -->

**Its contracts say:**

- which bytes a call leaves: `mem_copy` and `mem_move` the source's, as they were
  before; `mem_swap` each region's in the other, for regions of any size;
  `mem_set` the value given;
- that the regions of a copy or a swap do not overlap: the caller sees to it, and
  `mem_move` is there for those that do;
- what the comparisons mean: the same bytes, and nothing else;
- of an allocation, that it is NULL or a new block of as many bytes as asked, and that
  a product which would pass `usize` gives NULL;
- of a size rounded up, that it is a multiple, no less than the size, and by less than one
  alignment more: the nearest;
- whether a pointer's address is a multiple of an alignment, and that what
  `mem_get_alignment` gives is a power of two.

**They do not say** that `mem_secure_zero` leaves zeros: it writes through a pointer to
`volatile`, whose contents WP does not follow. Nor that `mem_get_alignment` gives the
greatest power of two. CBMC checks both. Past `memcmp`'s call it is as with `slice.h`.

**Coq proves** `mem_get_alignment`'s two, as it does `ptr.h`'s.

**CBMC** checks all 27, on ranges of up to 16 bytes, in one object or in two, and with
`malloc` failing or not. The swap's buffer has 8 bytes there, so that it is checked with
a loop and without.

The macros `mem_alloc_type`, `mem_copy_type` and their like are calls of these
functions with a size, and have no contract of their own.

### `core/arena.h`

<!-- trace.py: unit frama-c-arena -->

|  |  |
|:--|:--|
| 22 functions | `arena_alloc`, `arena_alloc_aligned`, `arena_alloc_aligned_zero`, `arena_alloc_zero`, `arena_as_bytes`, `arena_as_cbytes`, `arena_buffer_bytes`, `arena_buffer_cbytes`, `arena_capacity`, `arena_free_bytes`, `arena_free_cbytes`, `arena_init`, `arena_is_empty`, `arena_is_full`, `arena_mark`, `arena_remaining`, `arena_reset`, `arena_reset_secure`, `arena_reset_to`, `arena_try_alloc`, `arena_try_alloc_aligned`, `arena_used` |
| proved | **2903 of 2932 goals** (99.01%), by `frama-c-arena` in `4`, from `core/arena.h` with the memory model Typed+Cast |
| left | 29: **2 of its own**, below, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s |
| at other machine models | at 11 others in `11`: no goal is left that x86-64 proves |
| conditions covered | 64 of 66; `callsite_cover` |
| checked by CBMC | 23 functions |
| and by CPAchecker | claims of 17, sums of 21 |
| in Eva's programs | `arena` |
| smoke tests that fail | 14 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 2 | `arena_alloc_aligned_zero`, `arena_alloc_zero` | the bytes of an object that is there can be read and written as `char`: WP's memory model keeps objects and bytes apart | VERIFY-017 |

<!-- trace.py: end -->

**Its contracts say:**

- an invariant, `arena_invariant`, which every call keeps: the buffer can be written, and
  the offset is at most the capacity;
- of `arena_alloc` and `arena_alloc_aligned`, when they work: if and only if the padding
  and the size fit (`arena_can_fit`);
- of every allocation that works, where its block lies, and that it may be written; of
  one that does not, that it gives NULL, or `false`, and leaves the offset;
- that the zeroing ones leave zeros, two parts of which are left (the table above);
- that `arena_reset_to` goes back to a mark, and takes none that lies ahead;
- where the free bytes start, and how many there are;
- that a block lies at a multiple of its alignment (`arena_block_aligned`).

**A block's alignment is stated of the address that it is counted from**: that of the
first free byte, and the bytes skipped after it. That a pointer moved by `n` bytes has an
address `n` greater holds on each machine that CI tests, but C leaves it to the implementation
and WP's memory has no such rule. CBMC asks the block's own address.

**CBMC** checks the 23 functions, `arena_stats` among them, for any arena that the invariant
allows, with its buffer at any address modulo 16.

Conditions covered: two outcomes are left, an offset and its padding passing `usize`.
The invariant rules them out, and WP proves it; the code asks all the same (MCDC-003).

### `core/pool.h`

<!-- trace.py: unit frama-c-pool -->

|  |  |
|:--|:--|
| 21 functions | `pool_alloc`, `pool_alloc_zero`, `pool_as_bytes`, `pool_as_cbytes`, `pool_capacity`, `pool_get`, `pool_get_const`, `pool_init`, `pool_is_empty`, `pool_is_full`, `pool_memory_reserved`, `pool_memory_used`, `pool_object_size`, `pool_remaining`, `pool_reserved_bytes`, `pool_reserved_cbytes`, `pool_reset`, `pool_reset_secure`, `pool_try_alloc`, `pool_try_alloc_zero`, `pool_used` |
| proved | **3470 of 3499 goals** (99.17%), by `frama-c-pool` in `4`, from `core/pool.h` with the memory model Typed+Cast |
| left | 29: none of its own, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 2 of `arena.h`'s |
| at other machine models | at 11 others in `11`: no goal is left that x86-64 proves |
| conditions covered | 76 of 76 |
| checked by CBMC | 21 functions |
| and by CPAchecker | claims of 17, sums of 20 |
| in Eva's programs | `pool` |
| smoke tests that fail | 14 |

<!-- trace.py: end -->

**Its contracts say:**

- an invariant, `pool_invariant`: the pool's region holds `capacity` slots of
  `object_size` bytes, it lies in the arena, and at most `capacity` slots are in use;
- that an allocation gives the next slot, which may be written, all of it, and zeroed
  where the name says so; or NULL when none is left, and then as many are in use as
  before;
- that `pool_get` and `pool_get_const` give the slot at an index that is in use, and NULL
  for any other;
- how many bytes are in use and in all, and that the four views of bytes are those;
- that a reset takes every slot back, and keeps the region;
- of `pool_init`, that it makes an empty pool of as many slots as asked, each at a multiple
  of the default alignment, stated as in `arena.h`; or that it
  refuses, and then leaves the pool as it was, and the arena's offset.

**They do not say** when `pool_init` refuses. CBMC checks it.

**CBMC** checks the 21 functions: `pool_init` for sizes of up to 512 bytes and counts of up
to 32, and for either above `CANON_ARENA_MAX_SIZE`; the others for any pool of up to 32
slots.

### `core/region.h`

<!-- trace.py: unit frama-c-region -->

|  |  |
|:--|:--|
| 12 functions | `lifetime_assert_valid`, `region_assert_borrow_valid`, `region_assert_open`, `region_attach_arena`, `region_begin`, `region_end`, `region_has_parent`, `region_hook_count`, `region_id`, `region_is_open`, `region_register`, `region_set_parent` |
| proved | **3086 of 3118 goals** (98.97%), by `frama-c-region` in `4`, from `core/region.h` with the memory model Typed+Cast, `-wp-variant-with-terminates` |
| left | 32: **3 of its own**, below, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 2 of `arena.h`'s |
| at other machine models | at 11 others in `11`: no goal is left that x86-64 proves |
| conditions covered | 24 of 24 |
| checked by CBMC | 12 functions |
| and by CPAchecker | claims of 7, sums of 12 |
| in Eva's programs | `region` |
| smoke tests that fail | 14 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 1 | `region_begin` | a `Region` set to zero has no arena and no hook: WP loses what a compound literal stores | VERIFY-011 |
| 1 | `region_end` | a hook is a function: the contract asks it, and WP does not implement `\valid_function` | VERIFY-011 |
| 1 | `region_end` | a hook changes of its `Region` what the rule allows, and no more: no clause can say it of code behind a pointer | VERIFY-039 |

<!-- trace.py: end -->

**Its contracts say:**

- an invariant, `region_invariant`: at most `REGION_MAX_CLEANUP` hooks, and an arena that is
  sound, or none;
- that `region_register` takes a hook while there is room, and refuses it after that;
- that after `region_end` the region is closed, with no hook and no arena.

**They do not say** that `region_end` calls each hook, and in which order, nor that it
resets the arena: a contract does not see a call through a pointer. CBMC checks it.

**A hook is code of the program's**, behind a pointer. The caller sees to it that it is a
function, and that it keeps a rule, `region_hook_rule`, which the header writes out: it does not
end the same region, it leaves the region and its arena sound, and it changes the region's hooks
by `region_register` alone. ACSL cannot say this of code behind a pointer. So the rule is a
predicate without a definition, its comment is its meaning, and one goal of `region_end` stands on
it. Where a region has no hook, `region_end` claims that it ends; where it has one, that is the
hook's to keep.

**CBMC** checks the twelve functions, with up to eight hooks: that each is called once, last
first, with its own context, and then is gone; and that the arena attached is reset.

### `core/`'s other headers

- **`contract.h`**: its three functions have contracts. That the handler does not return is
  proved, in each unit that includes it, of the loop that stands for `abort()` under Frama-C.
  CBMC checks the handler as built, hosted and freestanding: what it prints, and that it
  stops.
- **`ownership.h`**: not proved by WP; CBMC. `DEFINE_OWNED` and `DEFINE_BORROWED` make eight
  functions, without a contract. CBMC checks them at `i32`, for NULL and for a pointer into an
  object.
- **`scope.h`** has a macro, `DEFER`, which expands where it is used, and a test for each way
  to leave a block. **`types.h`**, **`sizes.h`** and **`memops.h`** have types, constants
  and declarations.

### `semantics/error.h`

<!-- trace.py: unit frama-c-error -->

|  |  |
|:--|:--|
| 4 functions | `error_code`, `error_in_range`, `error_is_ok`, `error_message` |
| proved | **67 of 67 goals** (100.00%), by `frama-c-error` in `5`, from `semantics/error.h` with the memory model Typed |
| left | none |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 4 of 4 |
| checked by CBMC | — |
| in Eva's programs | `error` |
| smoke tests that fail | none |

<!-- trace.py: end -->

**Its contracts say** what each function gives, for every value of `Error` and for a
number that is none: `error_message` never NULL, the other three exactly. They do not
say that the message is a string that ends: asking WP that of a literal is asking what
it does not read.

### `semantics/option/`

<!-- trace.py: unit frama-c-option -->

|  |  |
|:--|:--|
| 16 functions | `option_T_and_then`, `option_T_combine_with`, `option_T_eq`, `option_T_expect`, `option_T_filter`, `option_T_get`, `option_T_is_none`, `option_T_is_some`, `option_T_map`, `option_T_none`, `option_T_or_else`, `option_T_replace`, `option_T_some`, `option_T_take`, `option_T_unwrap`, `option_T_unwrap_or` |
| proved | **222 of 228 goals** (97.37%), by `frama-c-option` in `5`, from `vmacros/vdrivers/option_verify.h` with the memory model Typed |
| left | 6: **6 of its own**, below |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 32 of 32; `callsite_cover` |
| checked by CBMC | 6 functions |
| and by CPAchecker | claims of 6 |
| in Eva's programs | `option` |
| smoke tests that fail | 1 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `option_T_and_then`, `option_T_combine_with`, `option_T_eq`, `option_T_filter`, `option_T_map`, `option_T_or_else` | what a caller passes to an Option's combinator is a function: `\valid_function` again | VERIFY-014 |

<!-- trace.py: end -->

`Option` is made by macros, so WP proves it at a type: the driver makes `Option<int>` with
the library's own macros and gives each function its contract.

**Its contracts say** whether the result holds a value, and which, of every function. For
the six that take a function of the caller's (`map`, `and_then`, `filter`, `combine_with`,
`or_else`, `eq`), the caller sees to it that it is one. Where they do not call it, they say
the whole result; where they do, what it says of its own, and no claim that it ends or
writes nothing, for that is the callback's to keep.

**CBMC** checks these six, with a callback that records how it was called: where the contract
says, once, and with the values there are.

### `semantics/result/`

<!-- trace.py: unit frama-c-result -->

|  |  |
|:--|:--|
| 17 functions | `result_T_E_and`, `result_T_E_and_then`, `result_T_E_eq`, `result_T_E_err`, `result_T_E_expect`, `result_T_E_get_err`, `result_T_E_get_ok`, `result_T_E_is_err`, `result_T_E_is_ok`, `result_T_E_map`, `result_T_E_map_err`, `result_T_E_ok`, `result_T_E_or`, `result_T_E_or_else`, `result_T_E_unwrap`, `result_T_E_unwrap_err`, `result_T_E_unwrap_or` |
| proved | **207 of 213 goals** (97.18%), by `frama-c-result` in `5`, from `vmacros/vdrivers/result_verify.h` with the memory model Typed |
| left | 6: **6 of its own**, below |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 28 of 28; `callsite_cover` |
| checked by CBMC | 5 functions |
| and by CPAchecker | claims of 5 |
| in Eva's programs | `result` |
| smoke tests that fail | none |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `result_T_E_and_then`, `result_T_E_eq` 2, `result_T_E_map`, `result_T_E_map_err`, `result_T_E_or_else` | what a caller passes to a Result's combinator is a function: `\valid_function` again | VERIFY-015 |

<!-- trace.py: end -->

As `Option`, at `Result<int, VErr>`, where `VErr` is an enumeration, so that the union has two
types. **Its contracts say** which of the two the result holds, and its value. WP warns that
it does not see a union read by another member than was written; the library never does that,
for it reads each where `is_ok` says so.

**CBMC** checks the five that take a function.

### `semantics/borrow.h`

<!-- trace.py: unit frama-c-borrow -->

|  |  |
|:--|:--|
| 24 functions | `borrowed_bytes_empty`, `borrowed_bytes_eq`, `borrowed_bytes_from`, `borrowed_bytes_from_cbytes`, `borrowed_bytes_from_lifetime`, `borrowed_bytes_get`, `borrowed_bytes_is_valid`, `borrowed_bytes_len`, `borrowed_bytes_slice`, `borrowed_ptr_eq`, `borrowed_ptr_from`, `borrowed_ptr_from_lifetime`, `borrowed_ptr_get`, `borrowed_ptr_is_valid`, `borrowed_ptr_null`, `borrowed_str_empty`, `borrowed_str_eq`, `borrowed_str_from`, `borrowed_str_from_cstr`, `borrowed_str_from_lifetime`, `borrowed_str_get`, `borrowed_str_is_valid`, `borrowed_str_len`, `borrowed_str_slice` |
| proved | **1614 of 1626 goals** (99.26%), by `frama-c-borrow` in `5`, from `semantics/borrow.h` with the memory model Typed+Cast |
| left | 12: **4 of its own**, below, 8 of `slice.h`'s |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: no goal is left that x86-64 proves |
| conditions covered | 36 of 38; `typed_cover` |
| checked by CBMC | 3 functions |
| and by CPAchecker | sums 3 |
| in Eva's programs | `borrow` |
| smoke tests that fail | 10 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 4 | `borrowed_bytes_eq` 2, `borrowed_str_eq` 2 | no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller sees to it, and WP does not implement `\dangling` | VERIFY-008 |

<!-- trace.py: end -->

**Its contracts say** what each borrow views and which label it carries, a cut of another
among them, that NULL gives an empty view, and that two borrows are equal if and only if
their bytes are.

`DEFINE_BORROWED_SLICE`'s nine functions have their contracts in the macro; `7`'s family
`borrow` proves them, at `i32`.

**What is proved is the build without `CANON_LIFETIME_DEBUG`**, where a borrow is a view and a
label. That a stale borrow is caught is tested, with that flag, by `borrow_test` and the
`lifetime-debug` builds.

**CBMC** checks `borrowed_bytes_eq` and `borrowed_str_eq`, which call `memcmp`, and
`borrowed_str_slice`.

### `semantics/diag.h`

<!-- trace.py: unit frama-c-diag -->

|  |  |
|:--|:--|
| 13 functions | `diag_clear`, `diag_depth`, `diag_frame_at`, `diag_has_error`, `diag_init`, `diag_latest`, `diag_latest_code`, `diag_print`, `diag_push`, `diag_render`, `diag_render_frame`, `diag_root`, `diag_root_code` |
| proved | **3090 of 3090 goals** (100.00%), by `frama-c-diag` in `5`, from `semantics/diag.h` with the memory model Typed+Cast, `-variadic-no-translation` |
| left | none |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: 3 left that x86-64 proves, `diag_push_valid_diag_ensures_push_frames_preserved_part11`, `diag_push_valid_diag_ensures_push_frames_preserved_part12`, `diag_push_valid_diag_ensures_push_shift_semantics_part05` |
| conditions covered | 86 of 88; `callsite_cover` |
| checked by CBMC | — |
| in Eva's programs | `diag` |
| smoke tests that fail | none |

<!-- trace.py: end -->

**Its contracts say**, of a push onto a chain that is not full, that the new frame comes last
and the others stay as they are; onto a full one, that the root cause stays, the frame after it
goes and the others move up. They say that a message and a text that is rendered end with a
terminator, and that NULL is answered with 0 or with nothing.

**They do not say** what the text is, nor that the strings a frame points to are still strings
after a push, which WP could not be brought to prove (VERIFY-073); the tests read both.

**Two axioms.** `snprintf` and `fprintf` are declared for Frama-C alone with contracts of the
project's own, for those of Frama-C's library stop WP here: that they write their buffer or
stream and no more, and that `snprintf` ends its text. C says the second only of a call that
succeeds (VERIFY-017).

### `data/vec/`

<!-- trace.py: unit frama-c-vec -->

|  |  |
|:--|:--|
| 37 functions | `vec_T_alloc`, `vec_T_append_array`, `vec_T_arena_alloc`, `vec_T_at`, `vec_T_capacity`, `vec_T_clear`, `vec_T_data`, `vec_T_empty`, `vec_T_extend`, `vec_T_fill`, `vec_T_first`, `vec_T_free`, `vec_T_get`, `vec_T_get_option`, `vec_T_get_unchecked`, `vec_T_init`, `vec_T_insert`, `vec_T_is_empty`, `vec_T_is_full`, `vec_T_iter_init`, `vec_T_iter_next`, `vec_T_last`, `vec_T_len`, `vec_T_lifetime_close_`, `vec_T_lifetime_open_`, `vec_T_pop`, `vec_T_pop_option`, `vec_T_push`, `vec_T_push_unchecked`, `vec_T_remaining`, `vec_T_remove`, `vec_T_remove_option`, `vec_T_set`, `vec_T_slice_get`, `vec_T_slice_init`, `vec_T_swap`, `vec_T_try_push` |
| proved | **5088 of 5177 goals** (98.28%), by `frama-c-vec` in `6`, from `vmacros/vdrivers/vec_verify.h` with the memory model Typed+Cast |
| left | 89: **48 of its own**, below, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `option.h`'s, 6 of `result.h`'s, 2 of `arena.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 160 of 162; `callsite_cover` |
| checked by CBMC | 7 functions |
| and by CPAchecker | sums 1 |
| in Eva's programs | `vec` |
| smoke tests that fail | 21 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 24 | `vec_T_fill` 24 | a vec's `fill`, a loop whose annotations this unit's preprocessing strips: with them the family `vec` proves it | VERIFY-039 |
| 22 | `vec_T_append_array` 8, `vec_T_insert` 7, `vec_T_remove` 7 | the bytes of an object that is there can be read and written as `char`: WP's memory model keeps objects and bytes apart | VERIFY-017 |
| 2 | `vec_T_alloc`, `vec_T_free` | what `malloc` gives is new, and may be freed: WP does not read the words that say so, `\fresh` and `\freeable` | VERIFY-008 |

<!-- trace.py: end -->

**Its contracts say**, at `int`:

- an invariant: at most `capacity` elements, in a buffer that is NULL exactly when the capacity
  is 0;
- of each call that works, how the length changes, the element that came or went, and that the
  others are as they were, or moved by one;
- of each that is refused, that nothing changed.

**What is left of it** is `insert`'s, `remove`'s and `append_array`'s moving of elements, in part: the
bytes go through `mem_move` and `mem_copy`, and WP's memory model keeps elements and bytes apart.
CBMC checks these three whole, on vectors of up to eight elements. And `fill`'s, a loop whose
annotations stand in the macro and are taken out of this unit: `7`'s family `vec`, which keeps them,
proves it all. `7` proves the same functions at a struct (`vec_struct`), and the three views of
`DEFINE_VEC_SLICE` (`vec_slice`).

**CBMC** checks the six functions in which goals are left, and `as_bytes`.

### `data/vec/vec_range.h`

<!-- trace.py: unit frama-c-vec-range -->

|  |  |
|:--|:--|
| one function | `vec_T_extend_from_range` |
| proved | **4641 of 4682 goals** (99.12%), by `frama-c-vec-range` in `6`, from `vmacros/vdrivers/vec_range_verify.h` with the memory model Typed+Cast, `-CC` |
| left | 41: none of its own, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `result.h`'s, 6 of `range.h`'s, 2 of `arena.h`'s |
| at other machine models | at Cortex-M4 in `10`: 1 left that x86-64 proves, `vec_int_extend_from_range_loop_invariant_5_preserved_part3`; `vec_int_extend_from_range_loop_invariant_5_preserved_part4` in one run and not in the next |
| conditions covered | 38 of 42 |
| checked by CBMC | — |
| in Eva's programs | `vec_range` |
| smoke tests that fail | 15 |

<!-- trace.py: end -->

**Its contract says**: after `Ok` the vector is longer by the range's count, element `k` of the new
ones is `current + k * step`, and the others are as they were. If one of the values does not fit
the element's type, or there is no room, an error, and the length is as it was. For `int` it also
says that the call works whenever there is room and every value fits.

**It does not say** when a call with room works at another type, nor what the slots past the
length hold after a refusal.

### `data/vec/vec_fmt.h`

<!-- trace.py: unit frama-c-vec-fmt -->

|  |  |
|:--|:--|
| 2 functions | `vec_T_to_stringbuf`, `vec_T_to_stringbuf_cb` |
| proved | **4724 of 4767 goals** (99.10%), by `frama-c-vec-fmt` in `6`, from `vmacros/vdrivers/vec_fmt_verify.h` with the memory model Typed+Cast, `-CC` |
| left | 43: **4 of its own**, below, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `result.h`'s, 4 of `borrow.h`'s, 2 of `arena.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 26 of 26 |
| checked by CBMC | its function |
| and by CPAchecker | sums 1 |
| in Eva's programs | `vec_fmt` |
| smoke tests that fail | 16 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 3 | `vec_T_to_stringbuf_cb` 3 | the formatter cannot change the loop's own variables: no clause can say it of code behind a pointer | VERIFY-042 |
| 1 | `vec_T_to_stringbuf_cb` | the formatter that a caller passes is a function: `\valid_function` again | VERIFY-042 |

<!-- trace.py: end -->

**Its contracts say** that the buffer stays a text, never shrinks, and keeps what it held; `false` for
NULL or a buffer without storage, `true` for an empty vector. **They do not say** which characters
are added, which `snprintf` chooses, nor which elements were written before a `false`; nor anything of
what the caller's formatter does beyond its answer.

**CBMC** checks that `to_stringbuf_cb` gives each element to the caller's formatter, in order, up to
the first that it refuses.

### `data/deque/`

<!-- trace.py: unit frama-c-deque -->

|  |  |
|:--|:--|
| 24 functions | `deque_T_capacity`, `deque_T_clear`, `deque_T_empty`, `deque_T_init`, `deque_T_is_empty`, `deque_T_is_full`, `deque_T_len`, `deque_T_lifetime_open_`, `deque_T_peek_back`, `deque_T_peek_back_option`, `deque_T_peek_front`, `deque_T_peek_front_option`, `deque_T_pop_back`, `deque_T_pop_back_option`, `deque_T_pop_front`, `deque_T_pop_front_option`, `deque_T_push_back`, `deque_T_push_back_unchecked`, `deque_T_push_front`, `deque_T_push_front_unchecked`, `deque_T_remaining`, `deque_T_swap`, `deque_T_try_push_back`, `deque_T_try_push_front` |
| proved | **1838 of 1850 goals** (99.35%), by `frama-c-deque` in `6`, from `vmacros/vdrivers/deque_verify.h` with the memory model Typed |
| left | 12: none of its own, 6 of `option.h`'s, 6 of `result.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 82 of 82 |
| checked by CBMC | — |
| in Eva's programs | `deque` |
| smoke tests that fail | 1 |

<!-- trace.py: end -->

**Its contracts say**, at `int`, that the size is at most the capacity and the tail lies `size` after the
head, around the ring: from this it follows that no index is taken modulo 0. A push at either
end puts the element there and leaves the others; a pop gives the one that is there; a refused
call changes nothing. The deque does not overlap its buffer: the caller sees to it.

### `data/queue.h`

`DEFINE_QUEUE`'s fourteen functions are calls of the deque's, with contracts of their own, which
say what a queue is: first in, first out. `7`'s family `queue` proves them from the deque's.

### `data/stack.h`

<!-- trace.py: unit frama-c-stack -->

|  |  |
|:--|:--|
| 14 functions | `stack_T_capacity`, `stack_T_clear`, `stack_T_init`, `stack_T_is_empty`, `stack_T_is_full`, `stack_T_len`, `stack_T_peek`, `stack_T_peek_option`, `stack_T_pop`, `stack_T_pop_option`, `stack_T_push`, `stack_T_push_unchecked`, `stack_T_remaining`, `stack_T_try_push` |
| proved | **5346 of 5411 goals** (98.80%), by `frama-c-stack` in `6`, from `vmacros/vdrivers/stack_verify.h` with the memory model Typed+Cast, `-CC` |
| left | 65: none of its own, 24 of `vec.h`'s, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `option.h`'s, 6 of `result.h`'s, 2 of `arena.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 5 of 6 |
| checked by CBMC | — |
| in Eva's programs | `stack` |
| smoke tests that fail | 22 |

<!-- trace.py: end -->

Calls of the vector's, each with the contract of the one that it calls: what was pushed last is
popped first, and a refused call changes nothing.

### `data/bitset.h`

<!-- trace.py: unit frama-c-bitset -->

|  |  |
|:--|:--|
| 32 functions | `bitset_and`, `bitset_as_borrowed_bytes`, `bitset_as_bytes`, `bitset_as_cbytes`, `bitset_assign`, `bitset_capacity`, `bitset_clear`, `bitset_clear_all`, `bitset_clear_padding`, `bitset_close`, `bitset_count`, `bitset_find_first`, `bitset_find_first_option`, `bitset_find_last`, `bitset_find_last_option`, `bitset_find_next`, `bitset_find_next_option`, `bitset_init`, `bitset_is_disjoint`, `bitset_is_empty`, `bitset_is_full`, `bitset_lifetime_close_`, `bitset_lifetime_open_`, `bitset_mask_of`, `bitset_not`, `bitset_or`, `bitset_set`, `bitset_set_all`, `bitset_test`, `bitset_toggle`, `bitset_word_of`, `bitset_xor` |
| proved | **3942 of 4015 goals** (98.18%), by `frama-c-bitset` in `6`, from `vmacros/vdrivers/bitset_verify.h` with the memory model Typed+Cast |
| left | 73: **17 of its own**, below, 19 of `bits.h`'s, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `option.h`'s, 4 of `borrow.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 150 of 150; `callsite_cover` |
| checked by CBMC | 18 functions |
| and by CPAchecker | sums 18 |
| in Eva's programs | `bitset` |
| smoke tests that fail | 17 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `bitset_count` 4, `bitset_find_last`, `bitset_is_full` | the bits of a set are those of its words, counted one by one, and none lies past its end. Coq proves it | VERIFY-455 |
| 5 | `bitset_clear`, `bitset_clear_padding` 2, `bitset_set`, `bitset_toggle` | no bit is set past the end of a bitset's last word; and a mask, a shift or a cast leaves a number within its bound. Coq proves it | VERIFY-444 |
| 3 | `bitset_clear_all`, `bitset_init`, `bitset_set_all` | a word of 0 has no bit set, and a word of ones has each: from a number to its bits, one at a time. Coq proves it | VERIFY-457 |
| 3 | `bitset_as_borrowed_bytes`, `bitset_as_bytes`, `bitset_as_cbytes` | the bytes of an object that is there can be read and written as `char`: WP's memory model keeps objects and bytes apart | VERIFY-017 |

<!-- trace.py: end -->

**Its contracts say:**

- an invariant: as many words as the capacity needs, and no bit set past its end
  (`bitset_pad`);
- which bit `set`, `clear`, `toggle` and `assign` change, and that the others stay;
- that `clear_all` leaves none set, and `set_all` every one (VERIFY-457);
- which bits `and`, `or` and `xor` leave, from what both sets held;
- what `is_disjoint` found;
- how many bits are set, by `count`, and by `is_full` whether all are, where the
  padding is clear, and that there are no more than the capacity (VERIFY-455);
- which bit `find_first`, `find_next` and `find_last` found: one that is set, and none
  before it, or behind; and where they found none, that none is set (VERIFY-455).

**Coq proves fourteen goals** that the provers leave, as WP states them, at x86-64 and at the
Cortex-M4. Five are in `tools/coq/masks.py` (`12`, VERIFY-444): that no bit is set past the end
after a bit was set, cleared or toggled, or the padding cleared, which leaves the other bits
alone. Nine are in `tools/coq/exact.py`: what the padding means, by which
`find_last` and `count` know that nothing is set from the capacity on; that a word's bits are
in the set as they are in the word; three inductions, over the bits of a set, for `count` and
`is_full` (VERIFY-455); and that a word of 0 stays 0 where it is moved, and a word of ones has
each bit, for `init`, `clear_all` and `set_all` (VERIFY-457). The three that are left ask that
the words can be read as bytes, in the views of them.

CBMC checks the counts and the searches too, with the compiler's own functions for a word
(VERIFY-431).

**Do not simplify `bitset_pad`.** It asks `capacity % 64` where `bitset_rem(bs)` would read better:
with that, a prover has to find the bound of a shift by itself, and took the runner's whole
memory twice (VERIFY-020).

**CBMC** checks the thirteen functions in which goals are left, and `find_first`, `find_next` and
the three `_option` forms, on sets of up to 192 bits.

### `data/array.h`

<!-- trace.py: unit frama-c-array -->

|  |  |
|:--|:--|
| 20 functions | `array_T_N_as_bytes`, `array_T_N_as_cbytes`, `array_T_N_as_slice`, `array_T_N_at`, `array_T_N_copy_from`, `array_T_N_equal`, `array_T_N_fill`, `array_T_N_fill_all`, `array_T_N_first`, `array_T_N_first_option`, `array_T_N_from_ptr`, `array_T_N_get`, `array_T_N_get_option`, `array_T_N_get_unchecked`, `array_T_N_last`, `array_T_N_last_option`, `array_T_N_len`, `array_T_N_set`, `array_T_N_size_bytes`, `array_T_N_zero` |
| proved | **2018 of 2038 goals** (99.02%), by `frama-c-array` in `6`, from `vmacros/vdrivers/array_verify.h` with the memory model Typed+Cast, `-CC` |
| left | 20: **6 of its own**, below, 8 of `slice.h`'s, 6 of `option.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 43 of 46; `callsite_cover` |
| checked by CBMC | 5 functions |
| and by CPAchecker | claims of 4, sums of 5 |
| in Eva's programs | `array` |
| smoke tests that fail | 18 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 4 | `array_T_N_as_bytes`, `array_T_N_as_cbytes`, `array_T_N_equal` 2 | the bytes of an object that is there can be read and written as `char`: WP's memory model keeps objects and bytes apart | VERIFY-017 |
| 2 | `array_T_N_equal` 2 | no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller sees to it, and WP does not implement `\dangling` | VERIFY-008 |

<!-- trace.py: end -->

**Its contracts say**, at `int` and 8, which element each call gives or changes, and that the others
stay. They name the count as `sizeof(x.items) / sizeof(x.items[0])`, for ACSL in a macro does not see
the macro's `N`. Of `len` and `size_bytes` they do not say what they give. `equal` compares
bytes, as it says: for a type with padding two equal values can differ there. Past `memcmp`'s
call it is as with `slice.h`.

**CBMC** checks `equal`, `as_bytes` and `as_cbytes`, and what `len` and `size_bytes` give.

### `data/stringbuf.h`

<!-- trace.py: unit frama-c-stringbuf -->

|  |  |
|:--|:--|
| 29 functions | `stringbuf_append`, `stringbuf_append_bytes`, `stringbuf_append_char`, `stringbuf_append_fmt`, `stringbuf_append_fmt_va`, `stringbuf_append_n`, `stringbuf_append_str`, `stringbuf_as_borrowed_bytes`, `stringbuf_as_borrowed_str`, `stringbuf_as_bytes`, `stringbuf_as_cbytes`, `stringbuf_as_str`, `stringbuf_buffer_as_borrowed_bytes`, `stringbuf_buffer_bytes`, `stringbuf_buffer_cbytes`, `stringbuf_capacity`, `stringbuf_clear`, `stringbuf_close`, `stringbuf_init_arena`, `stringbuf_init_buffer`, `stringbuf_is_arena_backed`, `stringbuf_is_empty`, `stringbuf_is_full`, `stringbuf_len`, `stringbuf_lifetime_close_`, `stringbuf_lifetime_open_`, `stringbuf_remaining`, `stringbuf_str`, `stringbuf_truncate` |
| proved | **4272 of 4305 goals** (99.23%), by `frama-c-stringbuf` in `6`, from `data/stringbuf.h` with the memory model Typed+Cast |
| left | 33: none of its own, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 4 of `borrow.h`'s, 2 of `arena.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 136 of 138 |
| checked by CBMC | — |
| in Eva's programs | `stringbuf` |
| smoke tests that fail | 16 |

<!-- trace.py: end -->

**Its contracts say:**

- an invariant, `stringbuf_wf`: there is a buffer, the length is below its capacity, and the text ends
  where the length says;
- of an append that works, which characters it added, a piece of the same buffer among them, and
  that those before are as they were;
- of one that does not fit, that the text is as it was.

**They do not say** which characters a formatted append adds, which `vsnprintf` chooses, nor that it
works. They ask that the format lies outside the buffer's free part, and do not ask it of what a `%s`
reads, for no contract sees that through the arguments: the header asks it of the caller. A text may
hold a terminator of its own, so that `strlen` may say less than the length.

**An axiom** declares `vsnprintf` for Frama-C alone: it ends its text, as C says it does.

### `data/range.h`

<!-- trace.py: unit frama-c-range -->

|  |  |
|:--|:--|
| 15 functions | `range_downfrom`, `range_downto`, `range_from_to`, `range_has_next`, `range_is_empty`, `range_is_valid`, `range_len`, `range_make`, `range_next`, `range_peek`, `range_peek_option`, `range_remaining`, `range_reset`, `range_skip`, `range_upto` |
| proved | **1671 of 1677 goals** (99.64%), by `frama-c-range` in `6`, from `vmacros/vdrivers/range_verify.h` with the memory model Typed |
| left | 6: **6 of its own**, below |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 62 of 62; `callsite_cover` |
| checked by CBMC | — |
| in Eva's programs | `range` |
| smoke tests that fail | 1 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `option_isize_and_then`, `option_isize_combine_with`, `option_isize_eq`, `option_isize_filter`, `option_isize_map`, `option_isize_or_else` | what a caller passes to an Option's combinator is a function: `\valid_function` again | VERIFY-014 |

<!-- trace.py: end -->

**Its contracts say** how many values are left, over the whole of `isize`: `range_len` gives it exactly,
`range_next` takes one away, and `range_skip(n)` takes `n`, or all there are. A range is sound when its
step is neither 0 nor the least number. `RANGE_FOR`, which a caller writes a loop with, has no
contract, and the values one after the other are not stated as a whole.

### `data/priority_queue.h`

<!-- trace.py: unit frama-c-priority-queue -->

|  |  |
|:--|:--|
| 24 functions | `pq_as_bytes`, `pq_as_cbytes`, `pq_capacity`, `pq_cmp_`, `pq_heapify`, `pq_init`, `pq_is_empty`, `pq_is_full`, `pq_left_child_`, `pq_len`, `pq_parent_`, `pq_peek`, `pq_peek_raw`, `pq_pop`, `pq_pop_raw`, `pq_push`, `pq_push_result`, `pq_remaining`, `pq_remove_at`, `pq_remove_at_result`, `pq_right_child_`, `pq_sift_down_`, `pq_sift_up_`, `pq_swap_` |
| proved | **4225 of 4259 goals** (99.20%), by `frama-c-priority-queue` in `6`, from `vmacros/vdrivers/priority_queue_verify.h` with the memory model Typed+Cast |
| left | 34: **1 of its own**, below, 11 of `memory.h`'s, 8 of `ptr.h`'s, 8 of `slice.h`'s, 6 of `result.h`'s |
| at other machine models | at Cortex-M4 in `10`: no goal is left that x86-64 proves |
| conditions covered | 77 of 78; `typed_cover` |
| checked by CBMC | 16 functions |
| and by CPAchecker | claims of 1, sums of 7 |
| in Eva's programs | `priority_queue` |
| smoke tests that fail | 14 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 1 | `pq_cmp_` | the queue's comparator is a function: `\valid_function` again | VERIFY-039 |

<!-- trace.py: end -->

**The comparator is any that writes nothing** and answers by the two elements' bytes and its context. The
elements may have any size.

**Its contracts say**, of every call:

- the structure (`pq_wf`): a buffer that is valid and apart from the queue, at most `capacity` elements,
  and no index that wraps;
- the order (`pq_heap`), for a comparator that is an order, as `compare.h` asks of each: no element comes
  before the one above it;
- the elements: each value is there as many times as before, but for the one that comes or goes.

| call | what it says |
|:--|:--|
| `pq_init` | an empty queue |
| `pq_heapify` | a heap, of the elements that the buffer held |
| `pq_push_result` | after `Ok` the element is there once more |
| `pq_pop_raw` | the front, which is gone, and every other is there |
| `pq_remove_at_result` | after `Ok` the element at that index is gone, and every other is there |
| `pq_peek_raw` | the front |

`pq_push`, `pq_pop`, `pq_remove_at` and the typed functions pass it on. That no element comes before the front
follows by an induction that the provers do not find: a loop proves it, in `7`'s family `pq_facts`. And three
programs go by the contracts alone, in `pq_callers`: two pops come in order; what a pop gives does not come after
what was pushed before it; the front of a queue made of any elements comes after none of them.

**CBMC** checks the order too, for any comparator that is one, on queues of up to seven elements, and the typed
functions at `int` on up to four.

### `data/hashmap/`

<!-- trace.py: unit frama-c-hashmap -->

|  |  |
|:--|:--|
| 24 functions | `hashmap_buffer_size`, `hashmap_capacity`, `hashmap_clear`, `hashmap_contains_key`, `hashmap_empty_`, `hashmap_empty_slots_`, `hashmap_find_`, `hashmap_get`, `hashmap_get_or_null`, `hashmap_init`, `hashmap_insert`, `hashmap_is_empty`, `hashmap_iter_next`, `hashmap_len`, `hashmap_lifetime_open_`, `hashmap_lifetime_restamp_`, `hashmap_load_factor`, `hashmap_put_`, `hashmap_remove`, `hashmap_set_`, `hashmap_take_`, `hm_home`, `hm_normalize_hash`, `hm_wrap` |
| proved | **2975 of 3022 goals** (98.44%), by `frama-c-hashmap` in `6`, from `vmacros/vdrivers/hashmap_verify.h` with the memory model Typed+Cast, `-CC` |
| left | 47: **13 of its own**, below, 20 of `bits.h`'s, 8 of `slice.h`'s, 6 of `result.h`'s |
| at other machine models | at Cortex-M4 in `10` and at MSP430X's, of 16 bits, in `10`: 1 left that x86-64 proves, `hm_home_ensures_home`; `hashmap_find_ensures_not_part1` in one run and not in the next |
| conditions covered | 75 of 76; `callsite_cover` |
| checked by CBMC | 14 functions |
| and by CPAchecker | claims of 1 |
| in Eva's programs | `hashmap` |
| smoke tests that fail | 10 |

Its own that are left:

| goals | in | why they are true, and why no prover finds it | argued in |
|--:|:--|:--|:--|
| 6 | `option_hashmap_val_t_and_then`, `option_hashmap_val_t_combine_with`, `option_hashmap_val_t_eq`, `option_hashmap_val_t_filter`, `option_hashmap_val_t_map`, `option_hashmap_val_t_or_else` | what a caller passes to an Option's combinator is a function: `\valid_function` again | VERIFY-014 |
| 6 | `result_hashmap_val_t_Error_and_then`, `result_hashmap_val_t_Error_eq` 2, `result_hashmap_val_t_Error_map`, `result_hashmap_val_t_Error_map_err`, `result_hashmap_val_t_Error_or_else` | what a caller passes to a Result's combinator is a function: `\valid_function` again | VERIFY-015 |
| 1 | `hm_home` | no bit is set past the end of a bitset's last word; and a mask, a shift or a cast leaves a number within its bound. Coq proves it | VERIFY-444 |

<!-- trace.py: end -->

**Its contracts say**, at `u64` keys and `int` values, for any hash function that writes nothing and gives equal
keys one hash:

| call | what it says |
|:--|:--|
| `insert` | after `Ok` the map has the new value for the key, and for each other key what it had; `Ok(true)` if it had no such key; an error if it had none and is at its limit, and then nothing has changed |
| `get`, `get_or_null`, `contains_key` | the value that the map has for the key; none if and only if it has no such key |
| `remove` | the value that the map had; the key is gone, and each other key keeps its value |
| `init`, `clear` | no key at all |
| `iter_next` | the next slot that is used, and none is passed over |

They rest on an invariant that every call keeps, of two parts. **Its shape**: a capacity from 1 to 2^30, and `len` the
number of the slots that are used, three quarters of them at most, or all of one or two. **Its order**, of each slot
that is used: it holds its key's hash, and lies `psl` places after the slot that the hash names, its home; if it is not
at home, the slot before it is used too, by an element as far from its own home, less one at the most; and no other slot
holds the same key.

A program states it with `HASHMAP_FN(maps_)(map, key, value)` and `HASHMAP_FN(lacks_)(map, key)`; six that use a map are
proved from this alone, in `7`'s family `hashmap_callers`. For keys of your own, `HASHMAP_KEY_HASH(k)` and
`HASHMAP_KEY_SAME(a, b)`, defined before the header is included, name the logic functions that the hash and the equality
compute, for WP and Eva alone.

**They do not say** what `load_factor` gives, nor anything of a capacity above 2^30. `hashmap_range.h`
and `hashmap_fmt.h` have no contract.

**Coq proves** that the slot that a hash names is one of the map's, `hm_home`'s goal, at
x86-64, and with its like at the Cortex-M4 and the MSP430 (`12`, VERIFY-444).

**CBMC** checks all sixteen functions of the three headers, `hashmap_range.h`'s and `hashmap_fmt.h`'s among them, on any
sound map of up to four slots: which element a call finds, and that the map is sound again.

### Without a proof by WP

- **`data/convenience/`** (`dynvec.h`, `smallvec.h`, `dynstring.h`), which grows in the heap, and **`hashmap_range.h`** and
  **`hashmap_fmt.h`**: no contract. Tested, fuzzed, every condition covered, and checked by CBMC, each function, with each
  allocation working or not (VERIFY-387, VERIFY-412).
- **Seventeen of `util/`'s functions**, below.
- **The macros that expand where they are used** (`DEFER`, `ARRAY_FOR`, `RANGE_FOR`, `DIAG_PUSH` and their like): no function, no
  contract. Their conditions are measured in `vmacros/coverage/callsite_cover.c`.

---

## The families of `7`

`7 · Proofs: -CC` proves the contracts that stand in macros' bodies, which Frama-C
keeps with `-CC`, and those of `algo/` and `util/`. Each family has a driver in
`vmacros/vdrivers/`, and its pin in `vmacros/vdrivers/cc_pins/`. The argument for
each goal that is left is in [`traceability.md`](traceability.md).

### `algo/`

| Module | Functions | Proved | What its contracts state | MC/DC |
|--------|----------:|-------:|--------------------------|------:|
| any_all | 4 | 96/100 | the answer: whether one element matches, or all | 8/8 |
| filter | 2 | 144/146 | how many elements it keeps, each a copy of an input element at its own index or a later one; not which | 12/12 |
| find | 3 | 152/159 | the answer: the first match, or that there is none | 10/10 |
| fold | 2 | 49/51 | the accumulator: what the step makes of each element in turn; and where a fold that can fail stops | 14/14 |
| map | 4 | 113/117 | the whole result: element i is what the mapping makes of element i | 4/4 |
| reverse | 4 | 108/109 | the whole result: element i after is element len - 1 - i before; and whether an array is a palindrome | 10/10 |
| search | 11 | 278/281 | the answers: the bounds, the match, the range of equal elements | 22/22 |
| sort | 8 | 776/779 | the array in order, no element after the next, with the elements it had, each as many times; not that equal ones keep their order; and whether an array is sorted | 38/38 |
| unique | 2 | 106/107 | how many elements it keeps, each a copy of an input element at its own index or a later one; not which | 8/8 |

Forty functions: the 21 generic ones of eight `*_impl.h` files, for elements of
any size, with contracts since VERIFY-370, and the 19 typed ones that the
modules' macros make, fold's two among them, proved at `int` since VERIFY-374.
They hold for any predicate or comparator that writes nothing; any mapping that
writes one element, made of the element it is given and of its context; and any
fold's step that writes the accumulator, made of what it held, of the element
and of the context (VERIFY-383). Each module has a driver,
`vmacros/vdrivers/<module>_verify.h`, and a family of its name in
`7 · Proofs: -CC`, which holds it to its pin. What is left is
argued there and in VERIFY-371: 23 calls of a callback, whose pointer WP cannot
say is a function, and `algo_find`'s four of `mem_copy`. `algo_sort` states
since VERIFY-388 that it leaves the array in order, with the elements it had,
and is held to that push's figure since VERIFY-394, the calls of the comparator
the three goals left. The lemmas that these proofs use, WP proves
only where it is asked for them, and no job did until VERIFY-388: the family
`lemmas` below does. Its first run left one, that elements whose bytes are what
they were have the values they had (`algo_held_bytes`): two steps lead to it
since VERIFY-394, and with them CI proves all 79, and holds them
(VERIFY-398).

**By the other tools.** CBMC checks each function's whole result, the contents
that the contracts leave out with it: the generic ones on arrays of up to 5
elements, the longer sorts of 10 and 16 (`tools/cbmc/algo.c`), the typed ones
on slices of up to 4 ints (`tools/cbmc/algo_typed.c`). CPAchecker holds each
free of signed overflow (VERIFY-373, VERIFY-377), and decides none of their
claims. Eva runs a program that calls them, at the ten machine models
(`tools/eva/programs/algo.c`, VERIFY-372). The macros `ALGO_FOLD` and
`ALGO_FOLD_RESULT`, which make no function, are tested and measured.

### The contracts in macros' bodies, and what the proofs stand on

What `7 · Proofs: -CC` proves beside `algo/`: the contracts written in the
bodies of macros, through drivers that use the macro and add no contract
(VERIFY-025). The first seven prove again, from the macro, what a driver of `4`
to `6` proves from contracts of its own, or the macro's functions that no other
job proves; `vec_slice`, `pq` and `queue` run WP on the functions they name alone. The
others below `queue` hold no function of the library's: `callers`,
`hashmap_callers` and `pq_callers` are 36 that use it; `data_lemmas`,
`hashmap_facts` and `pq_facts` are what the proofs of the queue, of the hash map
and of the priority queue's callers stand on; and the rest belongs to `algo/`'s
proofs and `util/`'s. The names left unproved are in `vmacros/vdrivers/cc_pins/`.

| Family | Functions | Proved | What it proves |
|--------|-----------|-------:|----------------|
| slice | `DEFINE_SLICE`'s 14 | 730/738 | at `i32`, with slice.h's own 27 |
| result | 17 | 207/213 | `CANON_RESULT(int, VErr)`'s |
| option | 16 | 222/228 | `CANON_OPTION(int)`'s |
| borrow | `DEFINE_BORROWED_SLICE`'s 9 | 1958/1970 | at `i32`, with borrow.h's own 24 |
| vec | 37 | 5145/5210 | `DEFINE_VEC(int)`'s, `fill`'s loop with its annotations |
| deque | 24 | 1838/1850 | `DEFINE_DEQUE`'s at `int` |
| vec_struct | 37 | 5143/5208 | the vector and Option at a struct of 16 bytes (VERIFY-037, VERIFY-038) |
| vec_slice | 3 | 83/84 | `DEFINE_VEC_SLICE`'s views at `int` (VERIFY-369) |
| pq | 17 | 238/246 | `DEFINE_PRIORITY_QUEUE`'s typed functions at `int` (VERIFY-369), which pass the queue's order on (VERIFY-427) |
| queue | 14 | 180/180 | `DEFINE_QUEUE`'s at `int`: first in, first out, from the deque's contracts (VERIFY-413) |
| callers | 27 | 400/400 | what a caller can prove from the contracts alone: five go on after a call that a full container refused (VERIFY-407), seventeen with what a call gave them (VERIFY-413), one asks two joined bitsets for a bit of each (VERIFY-422), and four go by what VERIFY-435 added |
| data_lemmas | none | 52/54 | every lemma that `data/`'s families use, and the hash map's; and that two claims false on purpose are not proved (VERIFY-413, VERIFY-414) |
| hashmap_facts | 5 | 85/85 | what the hash map's lemmas take as axioms, each by a loop, in functions that nothing calls (VERIFY-414) |
| hashmap_facts_lemmas | none | 4/4 | the three lemmas that `hashmap_facts` uses, in its driver (VERIFY-414) |
| hashmap_callers | 6 | 96/96 | what a program can prove of a map it uses, from the contracts alone, for any hash function (VERIFY-414) |
| pq_facts | 2 | 31/31 | what the priority queue's callers take as axioms, each by a loop, in functions that nothing calls: no element comes before the front, and a value that is counted is some element's (VERIFY-427) |
| pq_callers | 3 | 49/49 | what a program can prove of a queue it uses, from the contracts alone, for any comparator that is an order: two pops come in order; what a pop gives does not come after what was pushed before it; the front of a queue made of any elements comes after none of them (VERIFY-427) |
| pq_callers_lemmas | none | 4/4 | the three lemmas that `pq_callers` uses, in its driver (VERIFY-427) |
| counted | 1 | 16/16 | that equal elements are counted alike, which the sorts' lemmas take as an axiom: by a loop, in a function that nothing calls (VERIFY-388) |
| lemmas | none | 79/81 | every lemma that `algo/`'s families use; and that two claims false on purpose are not proved (VERIFY-388) |
| intern_alike | 1 | 15/15 | that texts of the same bytes have the same hash, which the string pool's lemmas take as an axiom: by a loop, in a function that nothing calls (VERIFY-406) |
| intern_alike_lemma | none | 2/2 | the one lemma that `intern_alike`'s proof uses, in its driver, which no job proved until VERIFY-413 |
| util_lemmas | none | 46/49 | every lemma that `util/`'s families use; and that three claims false on purpose are not proved (VERIFY-390, VERIFY-406) |

### `util/`

| Header | Contracts | Proved | MC/DC | Fuzzed | Notes |
|--------|----------:|-------:|------:|--------|-------|
| crc.h | 31 | 327/328 | 30/30 | yes | each CRC is its polynomial's division, bit by bit, for data of any length; and tested against the catalogue's check value and residue, AUTOSAR's seven against its specification's results (VERIFY-317) |
| file.h | — | — | 42/44 | no | the two misses, and those of `str/`, are explained in `docs/traceability.md` |
| log/log.h | — | — | 20/20 | no | |
| log/log_macros.h | — | — | — | no | macros alone, tested with log.h; the conditions of the checked ones are measured in `vmacros/coverage/callsite_cover.c` (VERIFY-382) |
| parse.h | 7 | 511/515 | 76/76 | yes | which text the C library reads, in which base, where the parser says it came, and that a failure gives no number |
| random.h | 8 | 128/133 | 28/28 | yes | PCG32's step and its number, and a bound kept; that a float drawn from a range lies in it, CBMC checks; tested against the numbers PCG's author publishes (VERIFY-328) |
| stopwatch.h | 7 | 59/59 | 2/2 | no | needs an operating system's clock; the ticks' conversion is the exact quotient, for any rate up to 18 GHz |
| str/intern.h | 8 | 348/351 | 32/32 | yes | the hash is FNV-1a's; and the pool gives one view for each text, a copy of it, and keeps those that it has given (VERIFY-406) |
| str/str.h | 9 | 270/270 | 49/50 | yes | each answer for strings of any length; the four functions that allocate have no contract |
| str/str_join.h | 2 | 539/540 | 43/46 | yes | `str_join`'s text, character by character; `cstr_join`'s memory and its end, its text CBMC's; `cstr_alloc_join` has no contract |
| str/str_split.h | 5 | 559/559 | 46/48 | yes | the parts are the text's runs, in order, all of them; and what each trim leaves |
| str/str_view.h | 5 | 241/245 | 22/22 | yes | each answer for views of any length |

Of `util/`'s 99 functions, 82 have a contract, for texts and data of any
length: 77 since VERIFY-390, since VERIFY-406 the four of the string pool's
table, and `parse_f32`, which came with VERIFY-445. Each header has a driver,
`vmacros/vdrivers/<header>_verify.h`, and a family of its name in
`7 · Proofs: -CC`, but `str_join.h`, whose two functions have one each. Their
first run proved 2615 of 2634 goals and refuted none, and each family is held
to it since VERIFY-394; `random`'s to a second run, which VERIFY-394 asked for
(VERIFY-398), and `intern`'s to what VERIFY-401 measured. The other 17 have none:
those that allocate from the heap, of which WP reasons weakly; and those that
write to a stream or take a list of arguments, whose effects ACSL cannot say of
the C library. CBMC checks each of the 99 against what its header says (VERIFY-389): for every text, message and file of a
few bytes, for any generator and any time, and whatever the C library, the
system and the heap answer that the standard lets them. A program that uses all
but `file.h`'s goes through Eva, at the ten machine models, to its end at each
(VERIFY-391, VERIFY-393, VERIFY-398; `tools/eva/README.md` says why each thing
that Eva leaves open there holds). CPAchecker reads CBMC's harnesses of all but `log.h`:
it holds 85 of the 94 free of signed overflow, and leaves nine without a
verdict; and it holds the claims of `parse.h`'s seven true, of five of
`random.h`'s eight and of five of `stopwatch.h`'s seven (VERIFY-394,
VERIFY-398). Each function was read against what its comment promises before,
and what did not hold was changed (VERIFY-328, VERIFY-329).

The goals that WP leaves, each true for every call that the contract admits:

| Function | Goals | What is asked | Why it holds |
|----------|------:|---------------|--------------|
| `crc_msb16_` | 1 | that `r << 1` fits an `int`, where `int` is wider than the register | `r` is 65535 at most, so the result 131070; WP knows no bound of a shift. Coq proves it (`12`, VERIFY-444) |
| `parse_i64`, `parse_u64`, `parse_f64`, `parse_f32` | 4 | that the end that `strtoll` and its kin give lies in the text | they stop at the terminator at the latest (C99 7.20.1.3, 7.20.1.4); Frama-C's contract of them says that it is the text's start or beyond, by any distance |
| `str_compare` | 4 | that the bytes given to `memcmp` are not dangling | a view's bytes can be read, by its own contract; WP has no model of `\dangling` ("slice.h", above) |
| `cstr_join` | 1 | that `""`, taken for a separator of NULL, is a string | its one byte is the terminator; WP does not read a literal's bytes |
| `intern_slot_` | 3 | that the bytes given to `str_equal` have been written, and are not dangling | the hash has read the bytes of the text that is asked for before; a slot's were copied there from such a text, and stay as long as the arena. That a text's bytes are written the contract leaves to the caller, as `str_valid` does; and WP has no model of `\dangling` |
| `random_u32` | 2 | that the rotation is below 32, and its complement | what is left of 64 bits after a shift by 59 is below 32, as is what a mask of 31 leaves; Coq proves both (`12`, VERIFY-444), and CBMC checks the number against PCG32's own for every state (VERIFY-389) |
| `random_range`, `random_f32_range`, `random_f64_range` | 3 | that a draw thrown away is drawn again only so often | the generator's period holds every draw, and no more than half of them are thrown away; no loop variant can say so |

`random`'s first run left five more: WP asked
that the results of `random_f32_range`'s and `random_f64_range`'s operations be
finite, which is no rule of C's where the arithmetic is IEEE 754's (C99 Annex F).
`max - min` may overflow, and the code asks whether it did: two of the five were
false for such bounds, and WP took them for granted in the branch that follows, so
that its goals proved nothing there. Since VERIFY-394 that check is off for this
header, as Eva's is, and CBMC checks both functions' results, in that branch too.

Every job that runs the tests runs theirs, those with sanitizers and Valgrind
among them, but where a target lacks what a header needs; and the library's
analyzers read each header: MISRA C:2012's addon, CERT C's checks, the three
compilers' and CodeQL ("The other builds", above).

### `integrations/`, tested and not proved

`integrations/autosar/canon_autosar.h` and
`integrations/threadx/canon_threadx.h` include AUTOSAR's and ThreadX's headers,
which are not here. The first is tested against stand-ins for them
(`docs/autosar-classic.md`), the second against ThreadX itself (`20 · ThreadX`,
`docs/threadx/README.md`).

---

## Why three provers

Alt-Ergo is the quickest on linear arithmetic and proves most; Z3 finds more with products,
divisions and arrays; CVC5 some that neither finds. A goal counts as proved when one of them
proves it, and each prover's own share moves from run to run.

opam's package of CVC5 has no program that Why3 can call. So the setup takes CVC5's own release
1.2.1 and names it to Why3 by hand (`.github/actions/framac-setup/action.yml`).
