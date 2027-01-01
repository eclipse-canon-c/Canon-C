# NASA's Power of Ten

How Canon-C stands against Gerard J. Holzmann's ten rules for
safety-critical code, "The Power of Ten" (NASA/JPL's Laboratory for
Reliable Software; IEEE Computer 39(6), June 2006,
[doi:10.1109/MC.2006.212](https://doi.org/10.1109/MC.2006.212)), rule by
rule. This is an assessment, not a claim of compliance: each rule is
marked met, met in spirit, or broken by design, with the evidence, and
where the library falls short, what and why.

It covers the library: the headers of `core/`, `semantics/`, `data/`,
`algo/`, `util/` and `integrations/`. The tests are not assessed. Written for
VERIFY-249 (2026-12-13) and revised for VERIFY-250; what CI holds is said with
each rule, and the rest was counted again for VERIFY-385 (2026-12-29), on the
code at that record, so a later change can move it. The last section but one
says how a program held to the rules can use the library.

## At a glance

| # | The rule, in short | Canon-C |
|---|--------------------|---------|
| 1 | Simple control flow: no `goto`, no `setjmp` or `longjmp`, no recursion | Met |
| 2 | Every loop has an upper bound a tool can prove | Met in spirit |
| 3 | No dynamic memory allocation after initialization | Broken by design |
| 4 | No function longer than a page, about 60 lines | Met |
| 5 | Two assertions a function, on average | Met in spirit |
| 6 | Data declared in the smallest scope | Met in spirit |
| 7 | Return values checked by the caller, parameters by the function | Met in spirit |
| 8 | The preprocessor kept to includes and simple macros | Broken by design |
| 9 | Pointers restricted: one level of dereference, no function pointers | Broken by design |
| 10 | Every warning on, none left; static analyzers, nothing left | Met in spirit |

- **Met**: the rule holds as Holzmann states it.
- **Met in spirit**: what the rule is for holds, by other means or with
  the exceptions named below.
- **Broken by design**: the library departs from the rule on purpose, for
  the reason given.

## 1. Simple control flow: met

The rule allows no `goto`, no `setjmp` or `longjmp`, and no recursion,
direct or through other functions.

- **No recursion.** GCC 13.3's call graph (`-fcallgraph-info`) of each
  unit `tools/size/size.py` builds, of `util/stopwatch.h` and of the
  AUTOSAR adapter, with and without `NDEBUG`, has no cycle among the
  library's functions. A call through a pointer, to a comparator, a hook
  or the contract handler, is to the caller's function, which the graph
  does not hold. Merge sort lost its recursion to MISRA C:2012's rule
  17.2 (VERIFY-068).
- **No `setjmp` or `longjmp` in the library.** Thirteen tests use them, the C++
  program's `cpp_test_c.c` among them, most through `test/support/fires.h`:
  their contract handler jumps back to the test, to check that a `require`
  fired.
- **No `goto`.** `util/file.h`'s `file_read_all_arena` had the last five,
  forward jumps to one label that closed the file; since VERIFY-329 the
  function that opens a file closes it, and what can fail in between is in
  a function of its own.
- A failed `require` leaves its function through the contract handler,
  which does not return: it aborts, or, in a freestanding build, traps
  or stops.

**What CI holds**: MISRA's rules 15.1 (`goto`) and 17.2 (recursion) have
no finding in the library: one fails the `misra` job. And since VERIFY-425 a
function that calls itself, by itself or through others, in GCC's call graph for
Cortex-M0+, Cortex-M4 or RV32 fails the `embedded` job, which adds up how much
stack each needs (`docs/stack-use.md`).

## 2. Loops with an upper bound: met in spirit

The rule asks that a tool can prove an upper bound on each loop's
iterations, and that a loop meant not to end can be proved not to.

The library's headers have 122 loops, the `do { } while (0)` of macros aside:

- **96 carry a `loop variant`**: every loop of a function that WP proves, in
  `core/memory.h`, `core/region.h`, `semantics/diag.h`, and `data/`'s array,
  bitset, hashmap, priority queue, string buffer and vector (`vec_fmt.h` and
  `vec_range.h` with it), since VERIFY-370 31 in `algo/`, and since VERIFY-390
  28 in `util/`. WP proves that 95 of them decrease, `region_end`'s since
  VERIFY-394, which asks for it where the call is claimed to end. The other is
  `vec_fmt.h`'s in `to_stringbuf_cb`: its body calls through a pointer, and WP
  loses the loop's variables across the call (VERIFY-039's G19, VERIFY-042).
- **5 are meant not to end**: the default handler's body under Frama-C, where
  it stands for `abort()` and WP proves it does not return (`terminates
  \false`); `contract_fail_`'s stop in a freestanding build without GNU
  extensions; the AUTOSAR adapter's after its safe state; and the ThreadX
  adapter's two, which hold a thread whose check failed, or everything.
- **11 belong to no function of the library**: the iteration macros a caller
  writes a loop with (`ARRAY_FOR`, `ARRAY_FOR_PTR`, `BITSET_FOR_EACH`,
  `HASHMAP_FOR_EACH`, and `RANGE_FOR`, defined three times), `ALGO_FOLD`'s and
  `ALGO_FOLD_RESULT`'s, which count up to a length, `DEFER`'s, which runs once,
  and `lifetime.h`'s compare-and-swap retry on MSVC, in a build with
  `CANON_LIFETIME_DEBUG`.
- **10 have none**: 7 in functions without a contract, one each of
  `util/file.h`, `util/str/intern.h`, `util/str/str_join.h` and `dynstring.h`,
  and three of the hashmap's formatting and ranges, which count up to a length,
  a capacity or a count; and 3 are `util/random.h`'s rejection loops
  (`random_range`, `random_f32_range`, `random_f64_range`), which draw again
  until a value falls in range and end with probability one, under no bound at
  all.

The rule holds where WP proves the loops, and every other loop is bounded
by its data, but for `random.h`'s three and the compare-and-swap retry,
which break it by design: an unbiased draw, and an atomic increment.

**What CI holds**: WP's proof jobs prove the 95 variants each time they run
their units, `algo/`'s and `util/`'s in `7 · Proofs: -CC`; the one left is
pinned by name.

## 3. No allocation after initialization: broken by design

- **A freestanding build allocates nothing.** `2 · Platforms`'
  `freestanding` job compiles each public header with `CANON_FREESTANDING`:
  77 of 88 do, and each of them calls only `memops.h`'s five functions,
  the contract handler and the compiler's helpers (item '34, VERIFY-177 and
  VERIFY-178). The arena, the pool and the region allocate from memory the
  caller gives them once.
- **A hosted build adds the heap**, which a program can call at any time:
  `core/memory.h`'s `mem_alloc`, `mem_free` and their kin, over `malloc`
  and `free`; a vector's constructor with a capacity, and its drop;
  `util/str/`'s copies (`str.h`, `str_join.h`); and `data/convenience/`'s
  `dynvec`, `dynstring` and `smallvec`, which grow with `realloc`.

The convenience layer is for programs that have a heap. A program held to
rule 3 uses the arena, the pool and the region, or builds freestanding.

**What CI holds**: the `freestanding` job's pins, each header freestanding
or refused and what it calls; MISRA's rule 21.3, deviated at each site
(MISRA-DEV-015).

## 4. Functions of about 60 lines: met

The rule counts a function on paper, "one line per statement and one line
per declaration", and sets about 60 lines.

- **Measured** by Frama-C's Metrics in `2 · Platforms`' `metrics` job, on
  the code as shipped (`NDEBUG`), for the 939 functions of the 52 headers that
  define any, those of the four types several headers share counted once (first
  for VERIFY-248; these are the pins'): 626 have up to 10 statements, 191 from
  11 to 20, 102 from 21 to 40, 17 from 41 to 60, and 3 more than 60.
- **The three over 60 are within it in their source.** Frama-C counts the
  code as it normalizes it: a function with several `return`s gets one, at
  a label, and each `return` becomes an assignment and, unless the label
  comes next, a `goto` to it, the two in a block. `semantics/error.h`'s
  `error_message`, 71 statements, is 27 lines, a `switch` that returns 23
  times. `file_read_stream_` (`util/file.h`), 61, has 33 lines of code among 47,
  and `cstr_join` (`util/str/str_join.h`), 71 since VERIFY-385, 47 among 58.
  `hashmap_insert`, 78, and `hashmap_remove`, 71, were over it until VERIFY-414
  gave their search and their loops functions of their own.
- Not measured: `util/stopwatch.h` and `integrations/`, which the job does
  not build.

**What CI holds**: each function's statements, pinned beside its
complexity (`tools/metrics/pins.txt`); since VERIFY-249 a change to one
fails the `metrics` job until a record pins it again.

## 5. Two assertions a function: met in spirit

The rule asks for two assertions a function on average, free of side
effects, each with a recovery when it fails.

- **Contracts**: `core/`, `semantics/` and `data/` carry 616 ACSL contracts,
  with 882 `requires` and 1920 `ensures` clauses, between four and five a
  contract, and 116 loop invariants (VERIFY-428); `algo/`, since VERIFY-370,
  43, with 139, 92 and 98. WP
  proves them, `core/`'s to `data/`'s in its 28 units and `algo/`'s in the
  families of `7`, but for the goals their pins name; CBMC and CPAchecker check
  `core/`'s and `algo/`'s functions against their harnesses' claims as well.
- **Checks at run time**: `require` and `require_msg`, on in the code as
  shipped, and `ensure` and `ensure_msg`, on in a debug build. As GCC compiles
  the 939 functions, they call the contract handler from 447 places as shipped,
  0.48 a function, and from 510 in a debug build; 674 functions have none, and
  90 have two or more. The explicit error returns (`ERR_INVALID_ARG` and the
  like), the recovery Holzmann asks for, are not counted.
- 81 functions of `util/` have a contract, 77 since VERIFY-390 and four since
  VERIFY-406, proved but for a few
  goals, each argued (VERIFY-394). Its other 17, `data/convenience/` and the hashmap's formatting and
  ranges have none: their checks are at run time only.

Where the contracts are, they state and prove more than two assertions a
function; the count at run time is below two.

**What CI holds**: WP's jobs prove the contracts, CBMC's and CPAchecker's
check the harnesses' claims. At run time, a test breaks each `require_msg` and
`ensure_msg` and checks that it is that one that fails, by its message, and
`8 · Records` fails on one without such a test (VERIFY-386,
`tools/contract_tests.py`). The count a function has is not held.

## 6. The smallest scope: met in spirit

- **One object at file scope**: `canon_contract_handler`, the program's
  one contract handler, defined in the one translation unit that sets
  `CANON_CONTRACT_IMPL`. In a build with `CANON_LIFETIME_DEBUG`, one more,
  `lifetime.h`'s region counter, static in its function. No unit's object,
  with or without `NDEBUG`, defines another.
- **Three locals could be narrower**, by Cppcheck's `variableScope` check
  in the `misra` job: `region_end`'s `h` (`core/region.h:517`) and
  `diag_push`'s `len` and `i` (`semantics/diag.h:434` and `:435`), each
  declared at the head of its function.

**What CI holds**: nothing: the `misra` job runs the check, with
`--enable=style`, but counts only MISRA's findings.

## 7. Return values and parameters: met in spirit

- **In the library, a function's value is used**: MISRA's rule 17.7 has
  no finding, and the C library's results are checked, CERT's ERR33-C
  with clang-tidy (none since VERIFY-077).
- **Errors come back as values**: `Result` and `Option`, and
  `checked.h`'s arithmetic, which returns whether it overflowed. A caller
  has to look to get the value.
- **A caller outside the library is not made to check**: no function
  carries `warn_unused_result` or `[[nodiscard]]`.
- **Parameters**: a function checks its pointers and ranges with
  `require_msg`, or returns `ERR_INVALID_ARG` (`hashmap_insert` checks its
  three pointers so). In the proved units, the contracts' `requires` say
  what a caller must pass, and WP checks the library's own calls against
  them.

**What CI holds**: MISRA's rule 17.7 (another finding fails the `misra`
job) and CERT's ERR33-C (a finding in the library's code fails its step).

## 8. The preprocessor: broken by design

The rule keeps the preprocessor to including headers and simple macros:
no token pasting, no variable arguments, every macro a complete
syntactic unit, and little conditional compilation.

The library's 116 headers define 955 macros. They depart from the rule in
four ways, each for a reason of its own:

- **Token pasting, which C forces**: 157 macros paste tokens (`##`), in 39
  headers. The generic families (`DEFINE_SLICE`, `Option`, `Result`, the
  vector, deque, hashmap and algorithms, through their `_mangle.h`
  headers) build each instance's names that way: C has no generics, and
  the families are how Canon-C gives typed containers, options and
  results without `void*` at the user's side. 37 macros stringize (`#`),
  `require` among them, to name the failed condition in its message.
- **Variable arguments, for formatting**: fourteen definitions, of nine names,
  take them. `diag.h`'s `DIAG_PUSH_FMT` and `log_macros.h`'s formatted macros
  pass a format and its arguments on to `snprintf` or to `log_fmt`, itself a
  function with variable arguments; the unformatted forms, `DIAG_PUSH` and
  `LOG_INFO` and the like, take none. `CANON_VALUE_` takes a structure's
  members, for C and for C++ (VERIFY-335), and `CANON_WP_SAYS_` an annotation,
  which is nothing where WP does not read it.
- **Half a statement, for convenience**: six expand to a `for` header for
  the caller's block: `ARRAY_FOR`, `ARRAY_FOR_PTR`, `BITSET_FOR_EACH`,
  `HASHMAP_FOR_EACH`, `RANGE_FOR` and `DEFER`. Nothing forces them: each
  iterates with functions a caller can call in a loop of their own
  (`bitset_find_first` and `bitset_find_next`, `range_has_next` and
  `range_next`, the hashmap's `iter_next`), and `DEFER`'s cleanup can be
  written out.
- **Conditional compilation, for configurations and targets**: 556 directives.
  285 are `#ifndef`/`#define` pairs, include guards and defaults a program can
  override; 271 choose a configuration (`NDEBUG`, `CANON_FREESTANDING`,
  `CANON_STRICT`, `CANON_NO_REQUIRE`, `CANON_NO_GNU_EXTENSIONS` and the like),
  a language, a compiler or a platform: the cost of one source for many targets
  and configurations.

**What CI holds**: nothing counts the macros. MISRA's rules 20.10 (`#` and
`##`, MISRA-DEV-003) and 17.1 (`<stdarg.h>`, MISRA-DEV-009) are set aside
for the whole library, and 20.7 at each site (MISRA-DEV-012).

## 9. Pointers: broken by design

The rule allows one level of dereference, none hidden in a macro or a
`typedef`, and no function pointers.

By design:

- **Function pointers are part of the interface**: comparators and
  predicates (`algo_cmp_fn`, `algo_pred_fn`), the map functions
  (`algo_map_fn`, `algo_map_inplace_fn`), the contract handler
  (`contract_handler_fn`), a region's cleanup hooks, `ownership.h`'s free
  function, and `Option`'s and `Result`'s combinators (`map`, `and_then`,
  `filter`, `or_else`, `eq` and the like). Callbacks are how C gives a
  generic algorithm its comparison, a program its contract handler and a
  region its cleanups.
- **Pointers to pointers are out-parameters**, C's way to return a second
  value, each written through once: `arena_try_alloc`, `pool_try_alloc`,
  `parse.h`'s end pointers, the hashmap iterator's key and value, and
  `algo_find`'s element. The array of strings that `cstr_join` and
  `cstr_alloc_join` join is only read. No expression dereferences twice
  with `**`.
- **The generic families' bodies dereference their parameters inside
  macros**, being functions written as macros (rule 8).

Not by design, two small deviations, known and kept for now:

- **A `typedef` hides a pointer**: `charp`, `char*` (`util/str/str.h`), so
  that the `Option` family, which pastes its names from one word, can make
  an `Option` of a string.
- **Member access goes two levels deep** at 16 lines: 12 of them
  `pool.h`'s `pool->arena->buffer`, two `borrow.h`'s `b->source_lt`, and
  two `vec_impl.h`'s iterator, `it->vec`. A local pointer to the arena, the
  lifetime or the vector would make each one level. `pool.h` is proved by
  WP, CBMC and CPAchecker, so its change waits for a record of its own.

**What CI holds**: nothing counts them. MISRA's rules 11.5 (`void*`
conversions, MISRA-DEV-006) and 18.4 (pointer arithmetic, MISRA-DEV-008)
are set aside for the whole library.

## 10. Warnings and analyzers: met in spirit

The rule asks for every warning at the compiler's most pedantic setting
with none left, from the first day, and one or more static analyzers run
every day, with none left.

- **Warnings**: CI's builds of the tests with GCC and Clang, and the
  embedded compile checks, use `-Wall -Wextra -Wpedantic -Werror`, and its
  builds with MSVC `/W4 /WX` (four warnings off, each for a test's
  purpose, `CMakeLists.txt`): a warning fails the build. They are not
  every warning the compilers have: `-Wconversion`, `-Wshadow` and the
  like, and Clang's `-Weverything`, are off.
- **Analyzers**: Cppcheck 2.13 and 2.19, with its MISRA C:2012 addon;
  clang-tidy 18, a set of correctness checks and CERT C's; GCC 14's
  `-fanalyzer`; MSVC's `/analyze`; Clang 18's static analyzer; and Frama-C's
  Eva and WP, CBMC and CPAchecker. A finding is fixed, or argued in
  [`deviations.md`](deviations.md) and pinned; a new one fails CI.
- **When**: on every push and pull request that changes what they read,
  and by hand. Nothing runs them each day.

None is left unargued, rather than none at all, and the analyzers run on
each change, rather than each day.

**What CI holds**: the flags, in `CMakeLists.txt` and
`tools/embedded_compile_check.sh`; the analyzers' pins
(`tools/analyzers/pins.txt`, the `misra` job's and the CERT step's).

## Using Canon-C under the rules

A program held to the Power of Ten can use Canon-C this way, and keep
its deviations to the ones it documents:

- **Build freestanding** (`CANON_FREESTANDING`): the library then reaches
  no heap (rule 3), and refuses the 12 headers that need the hosted C
  library, `data/convenience/`'s three among them. Allocate from the
  arena, the pool and the region, given their memory once, at
  initialization.
- **Leave out the loops without a bound** (rule 2): `util/random.h`'s
  `random_range`, `random_i32_range`, `random_f32_range` and
  `random_f64_range`, which draw again until a value falls in range (its
  other functions do not loop), and the scans of a string to its
  terminator; a text with its length, `core/slice.h`'s `str_t`, is scanned
  to the length.
- **Write loops and cleanups out** (rule 8), instead of `ARRAY_FOR`,
  `BITSET_FOR_EACH`, `HASHMAP_FOR_EACH`, `RANGE_FOR` and `DEFER`, with the
  functions they call.
- **Look at every result** (rule 7): `Result`, `Option` and `checked.h`'s
  overflow flags carry the errors, and nothing in the compiler makes a
  caller look; an analyzer can, MISRA's rule 17.7 with Cppcheck's addon,
  as CI checks the library itself.
- **Document function pointers as a deviation** (rule 9): the contract
  handler, set once at initialization with `contract_set_handler`, and
  the comparators, predicates and hooks the program passes. A program can
  leave out the algorithms that take them and the regions' hooks; it
  keeps the handler.
- **The warnings** (rule 10): CI builds the library with `-Wall -Wextra
  -Wpedantic -Werror`; under stricter flags, `-Wconversion` and the like,
  it is untested.

## How the counts were made

For VERIFY-249, and again for VERIFY-381, each on the code at that record, by
the same rules:

- **The call graph and the checks at run time**: each unit compiled by GCC
  13.3 with `-O0 -fkeep-inline-functions -fkeep-static-functions
  -fcallgraph-info`, with `NDEBUG` and without; a cycle searched for among
  the library's functions, and each measured function's calls to
  `contract_fail_` counted by call site.
- **The loops**: each `for`, `while` and `do` in the headers, comments and
  strings aside, a `do { } while (0)` not counted, with or without a
  `loop variant` in the annotation before it; the loops without one read.
- **The objects**: `nm` on each unit's object, with `NDEBUG`, without, and
  with `CANON_LIFETIME_DEBUG` and `CANON_CONTRACT_IMPL`.
- **The macros and contracts**: each `#define` and conditional directive
  in the headers, continuation lines joined and comments aside; each
  ACSL annotation and its clauses.
- **Cppcheck's and MISRA's findings**: the `misra` job's log in
  `3 · Static analysis & coverage` #172, Cppcheck 2.13.

See also [`misra-campaign.md`](misra-campaign.md) for MISRA C:2012,
[`cert-cwe.md`](cert-cwe.md) for CERT C, and
[`verification.md`](verification.md) for what CI checks overall.
