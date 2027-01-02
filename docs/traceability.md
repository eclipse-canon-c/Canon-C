# Traceability: what checks each header

For each header of the library, this page says which tests, measurements and
proofs stand behind it, and for each gap, why it is there. What a function has
to do is in its header, in words and, where it is proved, in its contract.

The tables are not written by hand. `tools/trace/trace.py` makes them from the
places where CI holds the same figures, and `8 · Records` compares this page with
them on every push (VERIFY-429). What was done, and when, is in
[`history.md`](history.md).

## Each header

A row for each header that a program includes. A generic module's files
(`option_impl.h`, `vec_decl.h` and the like) are counted with it.

| column | what it says |
|:--|:--|
| functions | how many the header defines; a generic module's, made for one type; those of an Option or a Result that it makes for its own answers among them |
| tests | the test of its own, and how many more include it. Each function that a program may call is called by a test, which `8` asks |
| MC/DC | of its conditions' outcomes, those that the tests take ("Coverage", below). A name is a file that uses its macros, whose conditions are counted there |
| WP: goals proved | what Frama-C's WP proves of the contracts, in the header's own unit, and by family where `7` proves it ("Proofs", below) |
| CBMC | the functions that a harness checks against a claim of its own, on inputs up to a bound |
| CPAchecker | of these, how many claims it decides too; "sums": where it decides that no sum passes its type |
| Eva | the program of `tools/eva/programs/` that runs it |

<!-- trace.py: matrix -->

### `core/primitives/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `bits.h` | 18 | `bits_test` | 40 of 40 | 225 of 244 | 18 | 18 | `bits` |
| `checked.h` | 35 | `checked_test` and 1 more | 92 of 92; `callsite_cover` | 768 of 768 | 33 | 31 | `checked` |
| `compare.h` | 24 | `compare_test` and 9 more | 8 of 8 | 268 of 268; their order 3156 of 3156 | 24 | 24 | `compare`, `compare_order` |
| `contract.h` | 2 | `contract_test` and 45 more | 4 of 4 | — | 3 | 3 | — |
| `lifetime.h` | 2 | `lifetime_test` | 1 of 2 | 4 of 4 | 1 | 1 | `lifetime` |
| `memops.h` | — | — | — | — | — | — | — |
| `ptr.h` | 21 | `ptr_test` and 1 more | 42 of 42 | 990 of 998 | 21 | 21 | `ptr` |
| `saturating.h` | 30 | `saturating_test` | 190 of 190 | 963 of 963 | 26 | 25, sums 28 | `saturating` |
| `sizes.h` | — | `sizes_test` and 3 more | — | — | — | — | — |
| `types.h` | — | `types_test` and 44 more | `callsite_cover` | — | — | — | — |

### `core/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `arena.h` | 22 | `arena_test` and 6 more | 64 of 66; `callsite_cover` | 2903 of 2932 | 23 | 17, sums 21 | `arena` |
| `memory.h` | 27 | `memory_test` and 2 more | 130 of 130 | 2120 of 2147 | 27 | 9, sums 27 | `memory` |
| `ownership.h` | 8 | `ownership_test` | `callsite_cover`; `typed_cover` | — | 8 | 8 | — |
| `pool.h` | 21 | `pool_test` and 2 more | 76 of 76 | 3470 of 3499 | 21 | 17, sums 20 | `pool` |
| `region.h` | 12 | `region_test` and 1 more | 24 of 24 | 3086 of 3118 | 12 | 7, sums 12 | `region` |
| `scope.h` | — | `scope_test` and 1 more | `callsite_cover` | — | — | — | — |
| `slice.h` | 27 | `slice_test` and 14 more | 72 of 72; `typed_cover`; `algo_typed_cover` | 531 of 539; `slice` 730 of 738 | 41 | 34, sums 41 | `slice` |

### `semantics/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `borrow.h` | 24 | `borrow_test` | 36 of 38; `typed_cover` | 1614 of 1626; `borrow` 1958 of 1970 | 3 | sums 3 | `borrow` |
| `diag.h` | 13 | `diag_test` | 86 of 88; `callsite_cover` | 3090 of 3090 | — | — | `diag` |
| `error.h` | 4 | `error_test` and 2 more | 4 of 4 | 67 of 67 | — | — | `error` |
| `option/option.h` | 16 | `option_test` and 12 more | 32 of 32; `callsite_cover` | 222 of 228; `option` 222 of 228 | 6 | 6 | `option` |
| `result/result.h` | 17 | `result_test` and 3 more | 28 of 28; `callsite_cover` | 207 of 213; `result` 207 of 213 | 5 | 5 | `result` |

### `data/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `array.h` | 20 | `array_test` and 1 more | 43 of 46; `callsite_cover` | 2018 of 2038 | 5 | 4, sums 5 | `array` |
| `bitset.h` | 32 | `bitset_test` and 2 more | 150 of 150; `callsite_cover` | 3942 of 4015 | 18 | sums 18 | `bitset` |
| `convenience/dynstring.h` | 23 | `dynstring_test` | 124 of 124 | — | 23 | — | — |
| `convenience/dynvec.h` | 24 | `dynvec_test` | 120 of 120 | — | 24 | — | — |
| `convenience/smallvec.h` | 24 | `smallvec_test` | 100 of 100 | — | 24 | — | — |
| `deque/deque.h` | 24 | `deque_test` and 3 more | 82 of 82 | 1838 of 1850; `deque` 1838 of 1850 | — | — | `deque` |
| `hashmap/hashmap.h` | 57 | `hashmap_test` and 2 more | 75 of 76; `callsite_cover` | 2975 of 3022 | 14 | 1 | `hashmap` |
| `hashmap/hashmap_fmt.h` | 1 | `hashmap_multi_test` and 1 more | 18 of 18 | — | 1 | — | — |
| `hashmap/hashmap_range.h` | 2 | `hashmap_multi_test` and 1 more | 16 of 16; `callsite_cover` | — | 2 | — | — |
| `priority_queue.h` | 26 | `priority_queue_test` and 3 more | 77 of 78; `typed_cover` | 4225 of 4259; `pq` 238 of 246 | 16 | 1, sums 7 | `priority_queue` |
| `queue.h` | 14 | `queue_test` and 1 more | — | `queue` 180 of 180 | — | — | — |
| `range.h` | 31 | `range_test` and 1 more | 62 of 62; `callsite_cover` | 1671 of 1677 | — | — | `range` |
| `stack.h` | 14 | `stack_test` and 1 more | 5 of 6 | 5346 of 5411 | — | — | `stack` |
| `stringbuf.h` | 29 | `stringbuf_test` and 5 more | 136 of 138 | 4272 of 4305 | — | — | `stringbuf` |
| `vec/vec.h` | 37 | `vec_test` and 5 more | 160 of 162; `callsite_cover` | 5088 of 5177; `vec` 5145 of 5210; `vec_slice` 83 of 84 | 7 | sums 1 | `vec` |
| `vec/vec_fmt.h` | 2 | `vec_fmt_test` | 26 of 26 | 4724 of 4767 | 1 | sums 1 | `vec_fmt` |
| `vec/vec_range.h` | 1 | `vec_test` | 38 of 42 | 4641 of 4682 | — | — | `vec_range` |

### `algo/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `any_all/any_all.h` | 4 | `any_all_test` and 1 more | 8 of 8; `algo_typed_cover` | `any_all` 96 of 100 | 4 | sums 4 | `algo` |
| `filter/filter.h` | 2 | `filter_test` and 1 more | 12 of 12; `algo_typed_cover` | `filter` 144 of 146 | 2 | sums 2 | `algo` |
| `find/find.h` | 3 | `find_test` and 1 more | 10 of 10; `algo_typed_cover` | `find` 152 of 159 | 3 | sums 3 | `algo` |
| `fold/fold.h` | 2 | `fold_test` and 1 more | 14 of 14 | `fold` 49 of 51 | 2 | sums 2 | — |
| `map/map.h` | 4 | `map_test` and 1 more | 4 of 4; `algo_typed_cover` | `map` 113 of 117 | 4 | sums 4 | `algo` |
| `reverse/reverse.h` | 4 | `reverse_test` and 1 more | 10 of 10; `algo_typed_cover` | `reverse` 108 of 109 | 4 | sums 4 | `algo` |
| `search/search.h` | 11 | `search_test` and 1 more | 22 of 22; `algo_typed_cover` | `search` 278 of 281 | 11 | sums 11 | `algo` |
| `sort/sort.h` | 8 | `sort_test` and 2 more | 38 of 38; `callsite_cover`; `algo_typed_cover` | `sort` 776 of 779 | 8 | sums 8 | `algo` |
| `unique/unique.h` | 2 | `unique_test` and 1 more | 8 of 8; `algo_typed_cover` | `unique` 106 of 107 | 2 | sums 2 | `algo` |

### `util/`

| header | functions | tests | MC/DC | WP: goals proved | CBMC | CPAchecker | Eva |
|:--|--:|:--|:--|:--|--:|--:|:--|
| `crc.h` | 31 | `crc_test` | 30 of 30 | `crc` 327 of 328 | 31 | sums 31 | `util` |
| `file.h` | 7 | `file_test` and 2 more | 42 of 44 | — | 7 | sums 3 | — |
| `log/log.h` | 5 | `log_test` and 1 more | 20 of 20; `callsite_cover` | — | 5 | — | `util` |
| `log/log_macros.h` | — | `log_test` | `callsite_cover` | — | — | — | — |
| `parse.h` | 75 | `parse_test` and 1 more | 76 of 76 | `parse` 511 of 515 | 7 | 7 | `util` |
| `random.h` | 8 | `random_test` | 28 of 28 | `random` 128 of 133 | 8 | 5, sums 8 | `util` |
| `stopwatch.h` | 7 | `stopwatch_test` | 2 of 2 | `stopwatch` 59 of 59 | 7 | 5, sums 7 | `util` |
| `str/intern.h` | 8 | `intern_test` and 1 more | 32 of 32 | `intern` 348 of 351 | 8 | sums 8 | `util` |
| `str/str.h` | 29 | `str_test` and 2 more | 49 of 50 | `str` 270 of 270 | 13 | sums 13 | — |
| `str/str_join.h` | 3 | `str_join_test` and 1 more | 43 of 46 | `str_join` 250 of 250; `cstr_join` 289 of 290 | 3 | sums 3 | `util` |
| `str/str_split.h` | 5 | `str_split_test` and 2 more | 46 of 48 | `str_split` 559 of 559 | 5 | sums 5 | `util` |
| `str/str_view.h` | 5 | `str_view_test` and 1 more | 22 of 22 | `str_view` 241 of 245 | 5 | sums 4 | `util` |

<!-- trace.py: end -->

Beside these: cppcheck's MISRA C:2012 addon, clang-tidy's CERT checks, the two
analyzers of GCC and Clang, and CodeQL read every header (`3`, `22`); each test
runs in all the builds of `1` and `2` and, where the target has room, on each
processor there; and a fuzzer gives most tests inputs of its own.

**Where no proof stands**, this does:

- **Macros and types alone**: `types.h`, `sizes.h`, `scope.h`, `log_macros.h`, and
  `memops.h`, which names the C library's functions. Their tests use each.
- **`ownership.h`**: its macros make functions, which CBMC and CPAchecker check.
- **`contract.h`**: its handler is part of what the proofs take for granted. CBMC
  and CPAchecker check it.
- **`data/convenience/`, `hashmap_fmt.h`, `hashmap_range.h`, `file.h` and `log.h`**:
  they allocate, print or write files, of which WP knows little. CBMC checks each
  function of theirs on small inputs.

## Coverage

`3 · Static analysis & coverage`, job `coverage`, builds the tests with GCC 14
and measures which lines, branches and conditions they take. MC/DC asks more
than branch coverage: each condition of a question has to decide it once by
itself, true and false.

<!-- trace.py: results -->

| of the library's | covered | of | in per cent |
|:--|--:|--:|--:|
| lines | 4,038 | 4,045 | 99.8 |
| functions | 1,064 | 1,065 | 99.9 |
| branches | 2,341 | 2,365 | 99.0 |
| conditions (MC/DC) | 2,857 | 2,886 | 99.0 |

<!-- trace.py: end -->

- **The build**: GCC 14, Debug, `--coverage -fcondition-coverage
  -DCANON_CHECKED_FORCE_FALLBACK -DCANON_BITS_FORCE_FALLBACK -DCANON_NO_REQUIRE`.
  The two `FORCE_FALLBACK` flags compile the portable code, which the compiler's
  builtins stand in for elsewhere. `CANON_NO_REQUIRE` leaves the run-time checks
  out, as the proofs do; `contract_test.c` and each header's own test ask that they
  fire.
- **What is counted**: the library's headers, not the tests. ctest registers 63
  tests, and three are left out: `header_combination_test` and
  `const_correctness_test`, which only have to compile, and `hashmap_multi_test`.
- **A macro's conditions** are counted in the file that uses it, and the tests are
  not counted. So 14 programs more, `vmacros/coverage/`, make each macro's
  functions or use it, and call them. `docs/vmacros.md` has the reasons.
- **A figure is the sum of all the tests.** What gcov prints for one test alone says
  less: it counts there the conditions of each function that the compiler put into
  that test, and the test need not take them.
- **What holds it**: a file whose count is not as `tools/coverage/pins.txt` has it
  fails the job, and so do the sums in `totals.txt`.

### What no test takes

An outcome is tested where a call can take it that keeps its function's
contract. What is left is what no such call can. Each has its argument:

<!-- trace.py: missed -->

| file | covered | of | what no test takes | argued in |
|:--|--:|--:|:--|:--|
| `core/arena.h` | 64 | 66 | an offset and the padding after it passing `usize`: an arena has 1 GB at the most | MCDC-003 |
| `core/primitives/lifetime.h` | 1 | 2 | a token's count coming to the mark of a static lifetime, which takes more than 2^32 calls | MCDC-013 |
| `data/hashmap/hashmap_impl.h` | 75 | 76 | a walk that finds no empty slot, where one is always left: WP proves it (`never`) | MCDC-021 |
| `data/priority_queue.h` | 77 | 78 | two equal indices given to the swap: no function of the queue does | MCDC-014 |
| `data/stringbuf.h` | 136 | 138 | the second pass of a formatted append failing, or giving another length, where the first did not | MCDC-016 |
| `semantics/borrow.h` | 36 | 38 | a view with a length and a null pointer, which the type forbids: WP proves the branch dead (`dead_by_invariant`) | MCDC-008 |
| `semantics/diag.h` | 86 | 88 | the depth of a full chain passing its bound, which WP proves dead (`dead_by_invariant_clamp`); and `snprintf` failing at a format that cannot fail | MCDC-009 |
| `util/file.h` | 42 | 44 | an allocation failing where the same arena was just seen to have the room | VERIFY-385 |
| `util/str/str.h` | 49 | 50 | the length of a text passing `usize`, where that has 64 bits | VERIFY-385 |
| `util/str/str_join.h` | 43 | 46 | the lengths' sum passing `usize`, where that has 64 bits; and a join that does not fit a buffer made for it | VERIFY-385 |
| `util/str/str_split.h` | 46 | 48 | a trim from the end meeting the start: the one from the start has stopped before it | VERIFY-372 |
| `vmacros/coverage/array_cover.c` | 43 | 46 | the size of an array that exists passing `usize` | VERIFY-052 |
| `vmacros/coverage/stack_cover.c` | 5 | 6 | a stack that is not empty having no top | VERIFY-049 |
| `vmacros/coverage/vec_cover.c` | 160 | 162 | a product passing `usize` that the check of the capacity above it has bounded: WP proves both dead | MCDC-010 |
| `vmacros/coverage/vec_range_cover.c` | 38 | 42 | a part of `vec_range.h`'s question whether the type can hold a value, which the type answers | MCDC-017 |

<!-- trace.py: end -->

### Each file that is covered whole

<!-- trace.py: whole -->

42 of the 57 files have each outcome covered:

`algo/any_all/any_all_impl.h` (8), `algo/filter/filter_impl.h` (12),
`algo/find/find_impl.h` (10), `algo/map/map_impl.h` (4),
`algo/reverse/reverse_impl.h` (10), `algo/search/search_impl.h` (22),
`algo/sort/sort_impl.h` (38), `algo/unique/unique_impl.h` (8), `core/memory.h`
(130), `core/pool.h` (76), `core/primitives/bits.h` (40),
`core/primitives/checked.h` (92), `core/primitives/compare.h` (8),
`core/primitives/contract.h` (4), `core/primitives/ptr.h` (42),
`core/primitives/saturating.h` (190), `core/region.h` (24), `core/slice.h`
(72), `data/bitset.h` (150), `data/convenience/dynstring.h` (124),
`data/hashmap/hashmap_fmt.h` (18), `data/hashmap/hashmap_range.h` (16),
`data/range.h` (62), `semantics/error.h` (4), `util/crc.h` (30),
`util/log/log.h` (20), `util/parse.h` (76), `util/random.h` (28),
`util/stopwatch.h` (2), `util/str/intern.h` (32), `util/str/str_view.h` (22),
`vmacros/coverage/algo_typed_cover.c` (56), `vmacros/coverage/callsite_cover.c`
(50), `vmacros/coverage/deque_cover.c` (82), `vmacros/coverage/dynvec_cover.c`
(120), `vmacros/coverage/fold_cover.c` (14), `vmacros/coverage/option_cover.c`
(32), `vmacros/coverage/result_cover.c` (6),
`vmacros/coverage/smallvec_cover.c` (100), `vmacros/coverage/typed_cover.c`
(74), `vmacros/coverage/vec_fmt_cover.c` (26),
`vmacros/vdrivers/result_verify.h` (22).

<!-- trace.py: end -->

`types.h`, `sizes.h`, `memops.h` and `queue.h` have no row: they have no condition.

## Proofs

Frama-C 29's WP, with Alt-Ergo 2.6.3, Z3 4.15.2 and CVC5 1.2.1 at 120 seconds a
goal, proves that each contract holds of the code: what the function leaves, what
it does not touch, that it ends, and that nothing in it is undefined. Each job
fails at a goal more or fewer, and at another name among those not proved.
`docs/verification.md` has what each header's contracts say, and the other machine
models.

### The units

A unit is a header with all that it includes, so that its goals count those of
the headers below it again. "Of these its own" are the goals not proved that are
about its own functions; the rest belong to a header below. `compare.h`'s order is a
driver's, and 47 goals that no prover finds are proved in Coq (`12`), and stay counted
here as not proved: 19 of `bits.h`, 8 of `ptr.h`, 2 of `memory.h`, 14 of `bitset.h`, one
of the hash map's, and in the families two of `random.h`'s and one of `crc.h`'s. So are
five that only the Cortex-M4 or the MSP430 leaves.

<!-- trace.py: units -->

| unit | functions | goals | proved | not | of these its own | argued in |
|:--|--:|--:|--:|--:|--:|:--|
| checked.h | 35 | 768 | 768 (100.00%) | 0 | — | — |
| saturating.h | 30 | 963 | 963 (100.00%) | 0 | — | — |
| bits.h | 18 | 244 | 225 (92.21%) | 19 | 19 | VERIFY-039, VERIFY-455 |
| compare.h | 24 | 268 | 268 (100.00%) | 0 | — | — |
| compare.h's order | — | 3156 | 3156 (100.00%) | 0 | — | — |
| ptr.h | 21 | 998 | 990 (99.20%) | 8 | 8 | VERIFY-440 |
| lifetime.h | 1 | 4 | 4 (100.00%) | 0 | — | — |
| slice.h | 27 | 539 | 531 (98.52%) | 8 | 8 | VERIFY-008 |
| memory.h | 27 | 2147 | 2120 (98.74%) | 27 | 11 | VERIFY-008, VERIFY-440 |
| arena.h | 22 | 2932 | 2903 (99.01%) | 29 | 2 | VERIFY-008, VERIFY-017, VERIFY-440 |
| pool.h | 21 | 3499 | 3470 (99.17%) | 29 | 0 | VERIFY-008, VERIFY-017, VERIFY-440 |
| region.h | 12 | 3118 | 3086 (98.97%) | 32 | 3 | VERIFY-008, VERIFY-011, VERIFY-017, VERIFY-039, VERIFY-440 |
| error.h | 4 | 67 | 67 (100.00%) | 0 | — | — |
| option | 16 | 228 | 222 (97.37%) | 6 | 6 | VERIFY-014 |
| result | 17 | 213 | 207 (97.18%) | 6 | 6 | VERIFY-015 |
| borrow.h | 24 | 1626 | 1614 (99.26%) | 12 | 4 | VERIFY-008 |
| diag.h | 13 | 3090 | 3090 (100.00%) | 0 | — | — |
| vec | 37 | 5177 | 5088 (98.28%) | 89 | 48 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-017, VERIFY-039, VERIFY-440 |
| deque | 24 | 1850 | 1838 (99.35%) | 12 | 0 | VERIFY-014, VERIFY-015 |
| bitset | 32 | 4015 | 3942 (98.18%) | 73 | 17 | VERIFY-008, VERIFY-014, VERIFY-017, VERIFY-039, VERIFY-440, VERIFY-444, VERIFY-455, VERIFY-457 |
| priority_queue.h | 24 | 4259 | 4225 (99.20%) | 34 | 1 | VERIFY-008, VERIFY-015, VERIFY-039, VERIFY-440 |
| range.h | 15 | 1677 | 1671 (99.64%) | 6 | 6 | VERIFY-014 |
| stringbuf.h | 29 | 4305 | 4272 (99.23%) | 33 | 0 | VERIFY-008, VERIFY-017, VERIFY-440 |
| vec_range.h | 1 | 4682 | 4641 (99.12%) | 41 | 0 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-017, VERIFY-440 |
| vec_fmt.h | 2 | 4767 | 4724 (99.10%) | 43 | 4 | VERIFY-008, VERIFY-015, VERIFY-017, VERIFY-042, VERIFY-440 |
| stack.h | 14 | 5411 | 5346 (98.80%) | 65 | 0 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-017, VERIFY-440 |
| array.h | 20 | 2038 | 2018 (99.02%) | 20 | 6 | VERIFY-008, VERIFY-014, VERIFY-017 |
| hashmap | 24 | 3022 | 2975 (98.44%) | 47 | 13 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-039, VERIFY-444, VERIFY-455 |
| **all** | 534 | 65063 | 64424 (99.02%) | 639 |  |  |

<!-- trace.py: end -->

### The families of `7`

Functions that a macro makes, and those of `algo/` and `util/`. WP runs on them
alone, and takes what they call by its contract. `callers`, `hashmap_callers` and
`pq_callers` are programs that use the library, proved from its contracts alone;
`lemmas`, `counted`, and those named `_facts` and `_lemmas` hold what the other proofs
stand on.

<!-- trace.py: families -->

| family | functions | goals | proved | not | argued in |
|:--|--:|--:|--:|--:|:--|
| `slice` | — | 738 | 730 (98.92%) | 8 | VERIFY-008 |
| `result` | — | 213 | 207 (97.18%) | 6 | VERIFY-015 |
| `option` | — | 228 | 222 (97.37%) | 6 | VERIFY-014 |
| `borrow` | — | 1970 | 1958 (99.39%) | 12 | VERIFY-008 |
| `vec` | — | 5210 | 5145 (98.75%) | 65 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-017, VERIFY-440 |
| `deque` | — | 1850 | 1838 (99.35%) | 12 | VERIFY-014, VERIFY-015 |
| `vec_struct` | — | 5208 | 5143 (98.75%) | 65 | VERIFY-008, VERIFY-014, VERIFY-015, VERIFY-017, VERIFY-440 |
| `vec_slice` | 3 | 84 | 83 (98.81%) | 1 | VERIFY-369 |
| `pq` | 17 | 246 | 238 (96.75%) | 8 | VERIFY-369 |
| `pq_facts` | 2 | 31 | 31 (100.00%) | 0 | — |
| `pq_callers` | 3 | 49 | 49 (100.00%) | 0 | — |
| `pq_callers_lemmas` | — | 4 | 4 (100.00%) | 0 | — |
| `queue` | 14 | 180 | 180 (100.00%) | 0 | — |
| `data_lemmas` | — | 54 | 52 (96.30%) | 2 | VERIFY-394 |
| `hashmap_facts` | 5 | 85 | 85 (100.00%) | 0 | — |
| `hashmap_facts_lemmas` | — | 4 | 4 (100.00%) | 0 | — |
| `hashmap_callers` | 6 | 96 | 96 (100.00%) | 0 | — |
| `callers` | 27 | 400 | 400 (100.00%) | 0 | — |
| `any_all` | 4 | 100 | 96 (96.00%) | 4 | VERIFY-371, VERIFY-374 |
| `filter` | 2 | 146 | 144 (98.63%) | 2 | VERIFY-371, VERIFY-374 |
| `find` | 3 | 159 | 152 (95.60%) | 7 | VERIFY-371, VERIFY-374 |
| `map` | 4 | 117 | 113 (96.58%) | 4 | VERIFY-371, VERIFY-374 |
| `reverse` | 4 | 109 | 108 (99.08%) | 1 | VERIFY-371 |
| `search` | 11 | 281 | 278 (98.93%) | 3 | VERIFY-371 |
| `sort` | 8 | 779 | 776 (99.61%) | 3 | VERIFY-371 |
| `unique` | 2 | 107 | 106 (99.07%) | 1 | VERIFY-371 |
| `fold` | 2 | 51 | 49 (96.08%) | 2 | VERIFY-374 |
| `counted` | 1 | 16 | 16 (100.00%) | 0 | — |
| `lemmas` | — | 81 | 79 (97.53%) | 2 | VERIFY-394 |
| `str_view` | 5 | 245 | 241 (98.37%) | 4 | VERIFY-394 |
| `str` | 9 | 270 | 270 (100.00%) | 0 | — |
| `str_split` | 5 | 559 | 559 (100.00%) | 0 | — |
| `str_join` | 1 | 250 | 250 (100.00%) | 0 | — |
| `cstr_join` | 1 | 290 | 289 (99.66%) | 1 | VERIFY-394 |
| `intern` | 8 | 351 | 348 (99.15%) | 3 | VERIFY-406 |
| `intern_alike` | 1 | 15 | 15 (100.00%) | 0 | — |
| `intern_alike_lemma` | — | 2 | 2 (100.00%) | 0 | — |
| `crc` | 31 | 328 | 327 (99.70%) | 1 | VERIFY-444 |
| `parse` | 7 | 515 | 511 (99.22%) | 4 | VERIFY-394 |
| `random` | 8 | 133 | 128 (96.24%) | 5 | VERIFY-394, VERIFY-444 |
| `stopwatch` | 7 | 59 | 59 (100.00%) | 0 | — |
| `util_lemmas` | — | 49 | 46 (93.88%) | 3 | VERIFY-394 |

<!-- trace.py: end -->

### Each goal that is left, and why it is true

<!-- trace.py: arguments -->

266 goals, by name, are left in all, and each has one of these 28 arguments:

| why it is true, and why no prover finds it | record | goals | in the units and families |
|:--|:--|--:|:--|
| what `malloc` gives is new, and may be freed: WP does not read the words that say so, `\fresh` and `\freeable` | VERIFY-008 | 7 | arena, bitset, memory, pool, priority-queue, region, stringbuf, vec, vec-fmt, vec-range, vec_struct |
| no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller sees to it, and WP does not implement `\dangling` | VERIFY-008 | 20 | arena, array, bitset, borrow, hashmap, memory, pool, priority-queue, region, slice, stringbuf, vec, vec-fmt, vec-range, vec_struct |
| a hook is a function: the contract asks it, and WP does not implement `\valid_function` | VERIFY-011 | 1 | region |
| a `Region` set to zero has no arena and no hook: WP loses what a compound literal stores | VERIFY-011 | 1 | region |
| what a caller passes to an Option's combinator is a function: `\valid_function` again | VERIFY-014 | 30 | array, bitset, deque, hashmap, option, range, vec, vec-range, vec_struct |
| what a caller passes to a Result's combinator is a function: `\valid_function` again | VERIFY-015 | 18 | deque, hashmap, priority-queue, result, vec, vec-fmt, vec-range, vec_struct |
| the bytes of an object that is there can be read and written as `char`: WP's memory model keeps objects and bytes apart | VERIFY-017 | 53 | arena, array, bitset, pool, region, stringbuf, vec, vec-fmt, vec-range, vec_struct |
| a vec's `fill`, a loop whose annotations this unit's preprocessing strips: with them the family `vec` proves it | VERIFY-039 | 24 | vec |
| the queue's comparator is a function: `\valid_function` again | VERIFY-039 | 1 | priority-queue |
| sums, shifts and masks of 32 or 64 bits, stated of unbounded integers. Coq proves those of `bits.h` | VERIFY-039 | 8 | bits, bitset, hashmap |
| a count of bits is 64 at the most. Coq proves it | VERIFY-039 | 1 | bits, bitset, hashmap |
| the next power of two is a power of two, no less than the value, and the nearest. Coq proves it | VERIFY-039 | 4 | bits, bitset, hashmap |
| a hook changes of its `Region` what the rule allows, and no more: no clause can say it of code behind a pointer | VERIFY-039 | 1 | region |
| the formatter that a caller passes is a function: `\valid_function` again | VERIFY-042 | 1 | vec-fmt |
| the formatter cannot change the loop's own variables: no clause can say it of code behind a pointer | VERIFY-042 | 3 | vec-fmt |
| an element's bytes can be read and written, and lie apart from the queue's: objects and bytes again | VERIFY-369 | 9 | pq, vec_slice |
| a comparator, a predicate or a mapping is a function: `\valid_function` again | VERIFY-371 | 14 | any_all, filter, find, map, reverse, search, sort, unique |
| the pointer that `algo_find` gives can be written byte by byte: objects and bytes again | VERIFY-371 | 4 | find |
| the same of the typed functions | VERIFY-374 | 9 | any_all, filter, find, fold, map |
| where `strtod` and its like stop in a text, and that a literal has an end: Frama-C's C library does not say it, or WP does not read it | VERIFY-394 | 9 | cstr_join, parse, str_view |
| a random number that will not do is drawn again, and one that will comes: no bound says when | VERIFY-394 | 3 | random |
| none of them is: they are false on purpose, and WP must not prove them | VERIFY-394 | 7 | data_lemmas, lemmas, util_lemmas |
| characters hold no address: `memcmp`'s question again | VERIFY-406 | 3 | intern |
| a mask of bits leaves a multiple of a power of two, and which; and the lowest bit of an address, alone, is a power of two. Coq proves it | VERIFY-440 | 10 | arena, bitset, memory, pool, priority-queue, ptr, region, stringbuf, vec, vec-fmt, vec-range, vec_struct |
| no bit is set past the end of a bitset's last word; and a mask, a shift or a cast leaves a number within its bound. Coq proves it | VERIFY-444 | 9 | bitset, crc, hashmap, random |
| the bits that a search has passed are clear, and it holds the rest; and a count made in pairs is the number of the bits. Coq proves it | VERIFY-455 | 7 | bits, bitset, hashmap |
| the bits of a set are those of its words, counted one by one, and none lies past its end. Coq proves it | VERIFY-455 | 6 | bitset |
| a word of 0 has no bit set, and a word of ones has each: from a number to its bits, one at a time. Coq proves it | VERIFY-457 | 3 | bitset |

<!-- trace.py: end -->

`docs/deviations.md` has each argument under its record, with the names of its
goals, and `tools/record_coverage.py` fails a push that leaves a goal without one.
