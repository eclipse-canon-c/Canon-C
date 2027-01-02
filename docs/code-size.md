# Code size and build cost

What each of Canon-C's headers costs: in flash, on three bare-metal
targets, and in the work it gives the compiler. Measured by
`tools/size/size.py` in `2 · Platforms`' embedded job, on every change to
the library (VERIFY-070). What a call takes of the stack is in
[`stack-use.md`](stack-use.md).

## What is measured

**Code size: each header's own functions, all of them.** Canon-C is
header-only, and almost every function is `static inline`: a program pays
for what it calls, and inlining spreads that over its callers. So the
figure is an upper bound that stays stable and comparable: the size of
every function a header defines, as if a program called each one.

- Each header is compiled alone with GCC's `-fkeep-inline-functions`, which
  keeps a body of every inline function, even one it inlines everywhere,
  and `-ffunction-sections`. The sizes are read with `nm -S`.
- A function counts for the header that defines it, as its entry in the
  debug information says (`DW_AT_decl_file`): the header itself, or its
  module's fragments (`_impl.h`, `_mangle.h`, `_decl.h`, `_defn.h`).
  Functions of the headers it includes count for those headers, and appear
  in their own rows.
- Four types are shared, each defined by more than one header under a
  guard, so that a program gets it once (MISRA-TOOL-006):
  `Result<_Bool, Error>`, by seven headers, and since VERIFY-329
  `Option<usize>`, `Result<usize, Error>` and `Result<str_t, Error>`, by
  two each, the first by three of `algo/`'s too since VERIFY-330. Each has a
  row of its own.
- A generic module has no code until it is instantiated. It is instantiated
  for `u32` (the hashmap for a `u64` key and an `int` value), and its
  figure is every function the instantiation adds. A container built on
  another (stack on vec, queue on deque, smallvec on vec) counts what it
  adds to an instantiated base. Each `algo/` module counts its functions
  over `void *` and its typed functions for `u32`.
- The separate-compilation forms (`_decl.h`, `_defn.h`) give the same
  functions as the header-only form, and are not measured apart.
  `util/stopwatch.h` needs an operating system's clock and is not measured.

**Targets**: Cortex-M0+ and Cortex-M4 (hard float), with newlib, by
arm-none-eabi-gcc; RISC-V RV32IMAC with picolibc, by riscv64-unknown-elf-gcc.
The versions are those of the pinned `ubuntu-24.04` runner's packages.

**Levels**: `-Os` and `-O2`.

**Contract settings**: as shipped for release, `NDEBUG` (`require()` on,
`ensure()` off), and with the checks off, `CANON_NO_REQUIRE` with `NDEBUG`
(both off), the setting for code whose contracts are proved
(`core/primitives/contract.h`). The difference between the two is what the
run-time checks cost.

**Build cost**, with the host's gcc: the tokens of Canon-C code the
compiler reads for each header alone, after preprocessing, which is exact
(tokens, not lines: a macro's expansion is one line however long, and the
generic modules are macros); and the time to compile it at `-O2`, which
varies from run to run on a shared machine, and is reported only.

## Reading the figures

A figure is what a header's functions take if a program calls all of them,
at one target, level and setting. A program that calls fewer pays less,
and at `-Os` and `-O2` the compiler may inline a small function into each
caller, which can cost more or less than one copy. For a program's own
cost, measure the program: its map file, or `size` on its image.

## The figures

From `tools/size/pins.txt`, which holds every figure, measured here with
the runner's toolchains. They are CI's first run (`2 · Platforms` #67,
VERIFY-070), figure for figure, but for what VERIFY-070's run 2 changed in
the measure: two of `core/memory.h`'s figures, whose function the first
run had counted for no header, and the tokens, which it counted as lines.
`util/random.h`'s row is VERIFY-072's, whose fixes gave its range
functions the full `i32` range, spans that overflow, infinite bounds, and a
draw again where rounding reached `max`. `semantics/diag.h`'s was
VERIFY-073's, whose shift of a full chain, a loop of frame copies where it
was a `memmove`, cost nothing at `-Os` and 2 to 12 bytes at `-O2`. It and
`data/array.h`'s are VERIFY-087's, whose `diag_init`, and array's `zero`
and `from_ptr`, store values of the type where they called `memset`, and
`from_ptr` copies element by element where it called `memcpy`: `diag.h`
22 to 32 bytes fewer at both levels, `array.h` 22 to 30 fewer at `-Os` and
10 to 16 more at `-O2`. VERIFY-091, which prints a size without `%zu`,
moved only tokens: `diag.h`'s 38 more, `data/hashmap/hashmap_fmt.h`'s 10;
at the twelve settings their bytes are the same. `core/pool.h`'s is
VERIFY-161's, whose `pool_init` writes the pool only once its reservation
is made: the same bytes at four settings (`-Os` as shipped at all three
targets, and RV32IMAC's `-Os` with checks off); 4 and 6 more at `-Os` with
checks off on the Cortex-Ms, and 4 more on Cortex-M4 at `-O2` as shipped;
2 to 16 fewer at the other five. VERIFY-163, whose contracts call the
handler through a function that does not return, `contract_fail_`, moved
44 rows' bytes: as shipped, the compiler leaves out what followed a failed
contract, and at `-O2` 43 rows are smaller, by 6 to 4,696 bytes, at `-Os`
41 or 42, by 2 to 858; at `-Os`, `dynstring.h` gains 2 or 20 bytes and
`vec_range.h` 2 to 4, and `contract.h`'s row the function, 20 to 24 bytes
at each setting. With checks off, five rows are 4 or 8 bytes smaller:
those of `option.h`, `bitset.h`, `range.h`, `hashmap.h` and `str.h`, whose
Options' and Results' `expect`, which calls the handler whatever the
checks, is in them. Each header that includes `contract.h` brings 53
tokens more. VERIFY-173 (issue #11) moved six rows' bytes: `error.h` 8
to 24 more, `error_message`'s case for `ERR_EMPTY`; `file.h` 66 to 226
more and a 24th function, `file_error_from_errno_`, which reads errno's
cause; and on RV32IMAC only, 2 or 4 more for `vec.h`, `deque.h`,
`stack.h` and `queue.h`, whose empty containers return 104, `ERR_EMPTY`,
too large for the compressed `c.li` that loaded 5. And 19 rows' tokens:
each header that includes `error.h` brings 8 more, `file.h` 106 in all.
VERIFY-175, which removed `hashmap_insert`'s `is_new_key`, a variable
never false, moved only tokens, 11 fewer in each of the three hashmap
rows; the compilers had already left the variable out, and at the twelve
settings the bytes are the same. VERIFY-177 added `core/primitives/memops.h`'s
row, which a hosted build reads as `<string.h>`: no function, and the 4
tokens every unit has of its own; `CANON_FREESTANDING`, which no setting
here defines, moved no other figure. Nor did VERIFY-178, which under that
macro leaves out the heap and takes `strlen` from the environment.
VERIFY-195, whose `diag_print` reads the depth once before its loop,
moved `diag.h`'s row: 4 bytes fewer at eight settings, 12 fewer at
RV32IMAC's `-Os`, the same at Cortex-M0+'s `-O2`, and 7 tokens more.
VERIFY-201, whose `bitset_mask_of` computes its shift count in 64 bits,
moved `bitset.h`'s row by its cast's 3 tokens, and no byte.
VERIFY-225, whose `bytes_equal` and `str_equal` find two empty views
equal wherever they point, moved `slice.h`'s row by 12 to 28 bytes more
at each of the twelve settings, and `borrow.h`'s by 4 to 16 more at
the six `-O2` settings, whose `borrowed_str_eq` has `str_equal` inlined;
and 35 rows' tokens: `slice.h` and each header that includes it bring
8 more. VERIFY-226, whose `mem_equal_bytes` does the same, moved `memory.h`'s
row by 6 to 14 bytes more at each of the twelve settings, and 26
rows' tokens: `memory.h` and each header that includes it bring 4
more. VERIFY-285, whose `diag_init` names its first frame's first member
where it wrote `{0}`, which GCC 4.9 warns of, moved only `diag.h`'s
tokens, 20 more, and VERIFY-286 pinned them; at the twelve settings its
bytes are the same. VERIFY-298, whose `mem_get_alignment` computes on the
address as a `usize`, not on `uintptr_t`, which CHERI refuses, moved
`memory.h`'s row at Cortex-M0+ only, as shipped: 4 bytes more at `-Os`
and 4 fewer at `-O2`; and 26 rows' tokens: `memory.h` and each header
that includes it bring 2 fewer. VERIFY-299, whose `mem_regions_overlap`,
`ptr_range_in_range`, `CANON_PTR_TAG_MASK` and `DEFINE_DYNVEC`'s extend
subtract addresses as `usize`, moved five rows at Cortex-M0+ only, as
shipped: at `-Os` `memory.h` 8 bytes fewer and `ptr.h` 4; at `-O2`
`sort.h` 4, `pool.h` 8 and `priority_queue.h` 16; and 31 rows' tokens:
`ptr.h` and each header that includes it, but not `memory.h`, bring 9 more,
and `memory.h` and each header that includes it 15. VERIFY-311 added
`core/primitives/saturating.h`'s row, thirty functions with no run-time
check, the same as shipped and with checks off: 1,136 to 1,574 bytes at
each target and level, and 2,539 tokens. No other header includes it, and
no other figure moved. VERIFY-314, whose `saturating_mul_usize` and
`saturating_mul_isize` multiply in the type twice as wide where the
pointer width has 32 bits or fewer, as each of these targets', moved its
row only: 1,012 to 1,496 bytes, 78 to 162 fewer, the most at Cortex-M0+;
the tokens, counted at the host's 64-bit width, did not move. VERIFY-317
added `util/crc.h`'s row: 31 functions, thirteen CRCs each with its
update and the five loops they share, 1,860 to 3,178 bytes as shipped and
696 to 1,892 with checks off, at each target and level, and 2,960 tokens;
its 26 run-time checks, each a pointer's `NULL` with a length, are 1,164
of its 1,860 bytes at Cortex-M4's `-Os`. No other header includes it, and
no other figure moved. VERIFY-328, which fixed defects in `util/`, moved
five rows. `file.h`, whose reads look for a byte more than there is room
for and whose writes read `fclose`'s answer: 56 to 104 bytes more at `-Os`;
at `-O2` 132 to 160 fewer as shipped and 18 to 60 more with checks off.
`intern.h`, whose table's size is a checked product: 16 to 64 more.
`random.h`, whose `random_seed` takes PCG's own steps: 20 to 40 more at
`-Os`, and 22 fewer to 8 more at `-O2`. `str.h`: 2 fewer to 16 more.
`str_view.h`, one check more: 36 to 86 more as shipped, none with checks
off. And three rows' tokens: `file.h` 71 more, `intern.h` 112 and
`str_view.h` 46. VERIFY-329, which gave `util/` the functions of v2.0.0
(API-003), made three rows, for the types two headers share now:
`bitset.h`'s row is without `Option<usize>`, and otherwise the same, and
`file.h`'s without `Result<usize, Error>`. As shipped, six rows moved.
`file.h`, its `Result` counted: 40 bytes fewer to 2 more at `-Os`, 96 to
126 more at `-O2`. `str_view.h`, five functions where it had 21: 358 to 636
fewer. `str_join.h`, three where it had four: 160 to 298 fewer.
`str_split.h`, whose parts have their lengths, and which returns an error
where there is no room for them all: 88 to 182 more. `intern.h`, which
returns a `Result`: 18 to 36 more at `-Os` and 240 to 358 at `-O2`.
`parse.h`, with a function more, for an integer's base, and an error of its
own for one too large: 128 to 210 more. And the tokens of six: `intern.h`
2,076 fewer, `str_view.h` 2,026, `file.h` 1,499 and `str_join.h` 309,
`str_split.h` 2,301 more and `parse.h` 110. VERIFY-330, which gave `algo/`
the functions of v2.0.0 (API-004), moved its eight rows but `fold.h`'s. As
shipped: `map.h` 112 to 216 bytes more and `any_all.h` 16 to 140, whose
slice functions check more of what they are given; `find.h` 16 to 114 more
and `search.h`, at RV32IMAC's `-O2` 222 fewer, elsewhere 16 to 158 more,
which return an `Option<usize>`; `reverse.h`, `sort.h`, `filter.h` and
`unique.h`, whose contracts take a null pointer where the length is 0, 4 to
20 more at `-Os`, and at `-O2` 184 to 312 for `reverse.h` and 4 fewer to 72
more for the other three. With the checks off three rows moved, those of
`find.h`, `map.h` and `search.h`: 4 to 56 more. And the tokens of the eight:
`find.h` 2,800 more, which includes `core/memory.h` now, `search.h` 824,
`map.h` 244, `any_all.h` 112, `filter.h` 24, `reverse.h` and `sort.h` 16
and `unique.h` 8. VERIFY-335, whose views, wrappers, ranges and Options name
their members by place, as C++17 needs them, moved only tokens: 39 rows', 12
to 150 fewer. VERIFY-336, which made `push`, `insert` and `extend` of
`dynvec.h` `static inline` as its other functions are, put them in its row:
`-fkeep-inline-functions` keeps what is inline, so that the row had been
without them, 21 functions of 24. It is 242 to 336 bytes more at `-Os` and
420 to 662 at `-O2`, and 3 tokens. VERIFY-339, whose `algo_sort` and
`algo_reverse` swap elements of any size with `mem_swap`, and whose
`algo_filter` filters in place, moved those three rows. As shipped,
`reverse.h` is 28 to 54 bytes fewer at `-Os` and 260 to 536 at `-O2`,
`sort.h` 32 to 52 fewer and 80 to 92, and `filter.h` 4 more and 36 to 40.
With the checks off, `reverse.h` is 10 to 18 fewer at `-Os` and 4 to 36 more
at `-O2`, `sort.h` up to 6 more and 50 to 208, and `filter.h` 4 to 6 more.
And the tokens: `reverse.h` 15 fewer, `filter.h` 14 and `sort.h` 9 more.
VERIFY-356, whose `hashmap_insert` looks a key up where the map is at its
load limit, moved `hashmap.h`'s row: 8 to 28 bytes more at `-Os` and 110
to 204 at `-O2`, where the compiler puts the look-up into `insert`, and
42 tokens more, as in the two headers that include it. The contracts that
VERIFY-370 gave `algo/` moved five of its rows, for its code names an element
before it hands it to a callback: 14 to 21 tokens more in each, and as shipped
on the Cortex-Ms `map.h` 4 bytes more at `-Os` and 8 at `-O2`, `search.h` 4 and
8 more at `-Os` and 12 and 8 at `-O2`. VERIFY-374's moved `fold.h`'s tokens, 2
more. An annotation moves bytes too, though it is no code: a failed check gives
the number of its line, and a larger number can take one instruction more. So
`memory.h` is 4 bytes more on the Cortex-M0+ since VERIFY-376, and `reverse.h`
4 more at `-Os` and 8 at `-O2`, on both Cortex-Ms, since VERIFY-380. VERIFY-382
gave `smallvec.h`'s `extend` a check that no count passes what an array can
have, 10 to 14 bytes in each of its figures. VERIFY-385, which repaired what an
audit had found, moved 29 rows' bytes. As shipped at `-Os`, `pool.h` is 250 to
268 bytes more, for each function that gives out a slot asks whether the arena
still holds it, and 16 to 24 fewer with the checks off, for its reset allocates
no more; `str_join.h` 252 to 302 more and `str.h` 152 to 154, which ask whether
a part lies in the result; `ptr.h` 100 to 156, `priority_queue.h` 56 to 108,
`dynstring.h` 56 to 78, `random.h` 24 to 44 and `dynvec.h` 16 to 30. `file.h`,
which reads by one path, is 102 to 144 fewer, and 456 to 472 at `-O2`. No other
row moves by more than 28 at `-Os`. All headers together are 910 to 1,010 bytes
more at `-Os` as shipped, and 170 at the most with the checks off. VERIFY-386
moved `file.h` alone: it stores one `'\0'` more, for an analyzer that does not
see the first, 16 bytes at the most. VERIFY-390's contracts in `util/` moved four
rows by their lines alone, as shipped on the two Cortex-Ms: `crc.h` 40 bytes more
at `-Os` on the Cortex-M0+, whose thirteen checks past line 510 take one
instruction more, and 16 at the most in every other figure. VERIFY-399 gave
`checked.h` five functions, at `i64`: 332 to 416 bytes in each of its figures,
and 404 tokens more in the rows of the 35 headers that include it. VERIFY-400
gave `slice.h` five, for a read-only view: 108 to 204 bytes, and 226 tokens more
in its row and in those of the 34 that include it. VERIFY-406 made the search and
the copy in `intern_string` functions of their own, a body of each kept for the
count: `intern.h` 68 to 96 bytes more at `-Os` and 128 to 500 at `-O2`, and 156
tokens. A program that makes a pool and uses it pays 8 bytes more at the most at
`-Os`, and 64 to 148 fewer at `-O2`. VERIFY-413's contracts moved three rows by
their lines alone, on the Cortex-M0+: `arena.h`, `pool.h` and `borrow.h`, 4 bytes
each. VERIFY-414 gave the hash map's search, its way in and its way out functions
of their own, a body of each kept for the count: `hashmap.h` 24 to 74 bytes more
at `-Os` and 392 to 470 at `-O2`, and 67 tokens fewer. A program that makes a map
and uses it pays 4 bytes fewer on the Cortex-M4 at `-Os`, 60 fewer on the
Cortex-M0+ and 22 fewer on RV32, and 228 more on the Cortex-M4 at `-O2`, where the
compiler puts the search into each function that asks for it. VERIFY-422's clauses
moved `bitset.h` by its lines alone: 4 bytes more on the Cortex-M0+, at both
levels, as shipped. VERIFY-427's contracts moved `priority_queue.h` by 6 tokens
and no byte. Since VERIFY-428 `mem_swap` takes two regions of any size, and the
sorts, `algo_reverse` and the priority queue have no loop beside it. As shipped, at
`-Os`: `sort.h` 38 to 76 bytes fewer, `reverse.h` 32 to 40, `priority_queue.h` 28 to
42, `memory.h` 30 fewer at the most. At `-O2`, where the compiler puts the swap into
each function that calls it: `sort.h` 196 to 254 more, `reverse.h` 88 to 154,
`priority_queue.h` 260 to 370, and `memory.h` 40 fewer to 4 more. A program that
sorts pays 2 bytes more on the Cortex-M4 at `-Os`, one with a queue 6, and one that
reverses none. VERIFY-435 gave the vector's sub-slice one question more: 2 to 8
bytes of `vec.h`; five headers moved by 4 or 8 on the Cortex-M0+ with their lines
alone, and `arena.h` by 4 with VERIFY-440's contracts. The figures below are in
bytes, at `-Os` as shipped unless the column says otherwise.

**All headers together**, every function kept:

| target | -Os, as shipped | -Os, checks off | -O2, as shipped | -O2, checks off |
|--------|----------------:|----------------:|----------------:|----------------:|
| cortex-m0plus | 48,472 | 33,052 | 67,856 | 49,172 |
| cortex-m4 | 47,798 | 33,038 | 64,706 | 47,534 |
| rv32imac | 56,516 | 37,710 | 78,360 | 54,718 |

The run-time checks are about three tenths of the code at `-Os`: on
Cortex-M4, 14,530 of 46,918 bytes, and about a quarter at `-O2`, 16,928 of
63,760 (before VERIFY-163, 15,508 of 44,536 and 30,664 of 71,202; before
VERIFY-311, whose header has no check, 12,364 of 41,498 and 14,498 of
55,228; before VERIFY-314, of 42,634 and 56,478; before VERIFY-317, of
42,510 and 56,384; before VERIFY-328, 13,528 of 44,370 and 15,638 of
59,272; before VERIFY-329, 13,582 of 44,530 and 15,522 of 59,244; before
VERIFY-330, 13,578 of 44,970 and 15,948 of 60,078; before VERIFY-336,
13,830 of 45,288 and 16,480 of 60,690; before VERIFY-339, 13,830 of 45,532
and 16,540 of 61,182; before VERIFY-356, 13,774 of 45,476 and 16,010 of
60,878; before VERIFY-370, 13,774 of 45,488 and 16,020 of 60,998; before
VERIFY-385, 13,790 of 45,514 and 16,044 of 61,032).
`require()` stays on in release builds by design
(`core/primitives/contract.h`); a program whose contracts are proved can
turn it off with `CANON_NO_REQUIRE`.

**Each header** (its own functions; "tokens", the build cost):

| header | functions | Cortex-M0+ | Cortex-M4 | RV32 | Cortex-M4, checks off | Cortex-M4, -O2 | tokens |
|--------|----------:|-----------:|----------:|-----:|---------------------:|---------------:|------:|
| `algo/any_all/any_all.h` | 4 | 480 | 472 | 636 | 188 | 504 | 9,445 |
| `algo/filter/filter.h` | 2 | 380 | 372 | 490 | 184 | 508 | 11,348 |
| `algo/find/find.h` | 3 | 416 | 404 | 540 | 198 | 500 | 12,143 |
| `algo/fold/fold.h` | 2 | 272 | 268 | 330 | 114 | 284 | 4,810 |
| `algo/map/map.h` | 4 | 604 | 592 | 786 | 202 | 620 | 8,484 |
| `algo/reverse/reverse.h` | 4 | 440 | 420 | 548 | 172 | 688 | 11,410 |
| `algo/search/search.h` | 11 | 1,454 | 1,390 | 1,688 | 534 | 2,042 | 11,745 |
| `algo/sort/sort.h` | 8 | 1,016 | 1,000 | 1,326 | 738 | 2,448 | 12,116 |
| `algo/unique/unique.h` | 2 | 280 | 268 | 370 | 130 | 308 | 11,188 |
| `core/arena.h` | 22 | 1,034 | 982 | 1,266 | 428 | 1,438 | 9,828 |
| `core/memory.h` | 27 | 1,316 | 1,200 | 1,562 | 686 | 1,392 | 8,141 |
| `core/ownership.h` | 0 | 0 | 0 | 0 | 0 | 0 | 362 |
| `core/pool.h` | 21 | 1,314 | 1,202 | 1,464 | 500 | 1,796 | 11,587 |
| `core/primitives/bits.h` | 18 | 548 | 724 | 860 | 724 | 780 | 719 |
| `core/primitives/checked.h` | 35 | 1,432 | 944 | 1,146 | 944 | 1,006 | 2,489 |
| `core/primitives/compare.h` | 24 | 752 | 690 | 752 | 690 | 856 | 1,295 |
| `core/primitives/contract.h` | 3 | 212 | 216 | 268 | 216 | 236 | 362 |
| `core/primitives/lifetime.h` | 0 | 0 | 0 | 0 | 0 | 0 | 106 |
| `core/primitives/memops.h` | 0 | 0 | 0 | 0 | 0 | 0 | 4 |
| `core/primitives/ptr.h` | 21 | 984 | 942 | 1,252 | 218 | 942 | 4,714 |
| `core/primitives/saturating.h` | 30 | 1,232 | 1,012 | 1,320 | 1,012 | 1,156 | 2,539 |
| `core/primitives/sizes.h` | 0 | 0 | 0 | 0 | 0 | 0 | 199 |
| `core/primitives/types.h` | 0 | 0 | 0 | 0 | 0 | 0 | 90 |
| `core/region.h` | 12 | 684 | 634 | 844 | 156 | 686 | 11,129 |
| `core/scope.h` | 0 | 0 | 0 | 0 | 0 | 0 | 4 |
| `core/slice.h` | 27 | 792 | 906 | 758 | 772 | 1,114 | 1,764 |
| `data/array.h` | 20 | 592 | 570 | 720 | 312 | 652 | 7,161 |
| `data/bitset.h` | 32 | 1,572 | 1,740 | 1,986 | 1,376 | 2,602 | 13,164 |
| `data/convenience/dynstring.h` | 23 | 900 | 878 | 1,238 | 878 | 1,668 | 10,040 |
| `data/convenience/dynvec.h` | 24 | 732 | 696 | 936 | 696 | 1,106 | 9,806 |
| `data/convenience/smallvec.h` | 24 | 912 | 850 | 1,076 | 766 | 1,076 | 15,907 |
| `data/deque/deque.h` | 24 | 1,150 | 1,110 | 1,196 | 836 | 1,318 | 4,299 |
| `data/hashmap/hashmap.h` | 57 | 3,124 | 3,254 | 3,416 | 2,272 | 4,236 | 10,264 |
| `data/hashmap/hashmap_fmt.h` | 1 | 256 | 244 | 344 | 188 | 460 | 19,315 |
| `data/hashmap/hashmap_range.h` | 2 | 268 | 276 | 294 | 198 | 316 | 26,020 |
| `data/priority_queue.h` | 26 | 1,480 | 1,384 | 1,822 | 816 | 2,614 | 12,503 |
| `data/queue.h` | 14 | 156 | 128 | 180 | 94 | 712 | 4,623 |
| `data/range.h` | 31 | 1,100 | 1,134 | 1,272 | 864 | 1,398 | 4,826 |
| `data/stack.h` | 14 | 284 | 252 | 354 | 142 | 588 | 14,772 |
| `data/stringbuf.h` | 29 | 1,104 | 1,016 | 1,254 | 756 | 1,212 | 13,077 |
| `data/vec/vec.h` | 37 | 1,316 | 1,272 | 1,416 | 1,176 | 1,728 | 14,311 |
| `data/vec/vec_fmt.h` | 2 | 122 | 108 | 184 | 108 | 136 | 17,787 |
| `data/vec/vec_range.h` | 1 | 160 | 166 | 168 | 166 | 298 | 16,306 |
| `semantics/borrow.h` | 24 | 524 | 588 | 620 | 462 | 738 | 5,725 |
| `semantics/diag.h` | 13 | 734 | 704 | 876 | 684 | 770 | 2,136 |
| `semantics/error.h` | 4 | 302 | 326 | 390 | 326 | 310 | 373 |
| `semantics/option/option.h` | 16 | 542 | 608 | 590 | 450 | 644 | 1,136 |
| `semantics/result/result.h` | 17 | 698 | 760 | 560 | 566 | 804 | 1,527 |
| `util/crc.h` | 31 | 1,930 | 1,864 | 2,314 | 696 | 2,888 | 2,960 |
| `util/file.h` | 7 | 1,000 | 930 | 1,238 | 694 | 1,326 | 12,968 |
| `util/log/log.h` | 5 | 282 | 298 | 346 | 298 | 572 | 1,978 |
| `util/log/log_macros.h` | 0 | 0 | 0 | 0 | 0 | 0 | 1,978 |
| `util/parse.h` | 75 | 3,816 | 4,012 | 4,146 | 3,088 | 4,154 | 5,159 |
| `util/random.h` | 8 | 932 | 920 | 1,374 | 680 | 1,820 | 1,276 |
| `util/str/intern.h` | 8 | 742 | 788 | 966 | 530 | 1,416 | 11,996 |
| `util/str/str.h` | 29 | 1,694 | 1,732 | 2,134 | 966 | 2,362 | 10,574 |
| `util/str/str_join.h` | 3 | 880 | 832 | 1,088 | 414 | 1,236 | 11,693 |
| `util/str/str_split.h` | 5 | 642 | 634 | 804 | 430 | 796 | 13,667 |
| `util/str/str_view.h` | 5 | 272 | 272 | 336 | 238 | 424 | 9,298 |
| Option<usize>, shared | 16 | 542 | 608 | 600 | 450 | 644 | – |
| Result<_Bool, Error>, shared | 17 | 604 | 608 | 640 | 410 | 640 | – |
| Result<str_t, Error>, shared | 17 | 768 | 838 | 862 | 640 | 934 | – |
| Result<usize, Error>, shared | 17 | 698 | 760 | 570 | 566 | 804 | – |

Headers with 0 functions are types and macros only, or, for
`core/primitives/lifetime.h`, code under `CANON_LIFETIME_DEBUG` alone, and
for `core/primitives/memops.h`, `<string.h>`. The
twelve settings, Cortex-M0+ and RV32 at `-O2` and with checks off among
them, are in the pins.

**Build cost.** Each header alone, with what it needs, brings at most
25,964 tokens of Canon-C (`data/hashmap/hashmap_range.h`, with the hashmap,
the vectors it needs and Option), and each compiles at `-O2` in a few
hundredths of a second.

## Where the figures come from

The embedded job (`2 · Platforms`) runs `size.py run` on every change that
can move them. It prints a table for each target, level and setting, and
the build cost of each header, in its log; posts one notice per target, one
for the build and one for the comparison with the pins; and uploads every
function's size as an artifact, `code-size`: `size_functions.csv`,
`size_headers.csv`, `build_headers.csv`.

Every figure is pinned (VERIFY-070's run 2): a change that moves one is
seen, and is pinned again with the change, from that change's run
(`size.py pin`), with its reason in the commit. Since VERIFY-070's run 3,
a figure not as pinned fails the job. `size.py table` prints this page's
tables from the pins, and since VERIFY-381 `8 · Records` fails where a row
here is not the one it prints.
