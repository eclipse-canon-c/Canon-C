# How much stack a call needs

A program for a microcontroller gives each task, and its interrupts, a stack
of a fixed size. This page says how much of it each header's functions need,
with all that they call in the library. The figures are GCC's own, taken by
`tools/stack/stack.py` in `2 · Platforms`' embedded job on every change to the
library (VERIFY-425).

## In short

- **Every need has a bound.** No function calls itself, by itself or through
  others, and no frame holds an array of variable length. A push that breaks
  either fails.
- **Most are small.** On a Cortex-M4, `-Os`, as shipped, half of the 940
  functions need at most 16 bytes, nine of ten at most 72, and 28 more than 128.
- **Two elements are exchanged through 64 bytes.** `mem_swap` keeps a buffer of
  `CANON_MEM_SWAP_MAX` bytes on the stack, whatever the size of the elements,
  and with it `algo_sort`, `algo_reverse` and the priority queue's pushes and
  pops: there a push on the queue needs 224 bytes, and a sort 232. Until
  VERIFY-428 the buffer had 256, and they needed 416 and 448. A program with
  small stacks defines less, for the whole build, and loses nothing where its
  elements are no larger: with `-D"CANON_MEM_SWAP_MAX=((usize)16)"` the push needs
  176 and the sort 192. One that exchanges larger elements often defines more.
- **`file_write_all_atomic` needs 600**: it keeps the name of its temporary
  file, 512 bytes, on the stack. It needs an operating system's files.

## What to add

GCC does not see these, and they are not in the figures:

- **What you hand to the library**: a comparator, a hash, a mapping, a
  formatter. Add what the largest of them needs.
- **The contract handler**, which a failed check calls. The default one prints
  by `fprintf` before it aborts. A handler of your own can do with less.
- **The C library's functions.** On a Cortex-M4 with Ubuntu's newlib, measured
  under QEMU: `memcpy` and `strlen` take 12 bytes at most, `strtod`, behind
  `parse_f64`, 184, `fprintf` some 400, and `snprintf` 400 to 500, or 640 where it
  prints a `double`. The printing ones are behind `stringbuf_append_fmt`,
  `dynstring_append_fmt`, `vec_fmt.h`, `hashmap_fmt.h`, `log.h` and `diag.h`.
- **The compiler's own functions**, for a 64-bit division, or for a `double`
  that the processor does not compute.
- **An interrupt's frame**, where it runs on the same stack.

## Each header

The most that one of its functions needs, in bytes, and which one that is on the
Cortex-M4 at `-Os` as shipped. A header that is not here has no functions.

| header | the function that needs most | Cortex-M0+ | Cortex-M4 | RV32 | Cortex-M4, checks off | Cortex-M4, -O2 |
|--------|------------------------------|-----------:|----------:|-----:|---------------------:|---------------:|
| `algo/any_all/any_all.h` | `algo_all` | 80 | 64 | 64 | 32 | 56 |
| `algo/filter/filter.h` | `algo_filter` | 96 | 88 | 80 | 44 | 72 |
| `algo/find/find.h` | `algo_find` | 96 | 96 | 96 | 52 | 64 |
| `algo/fold/fold.h` | `algo_fold_result_slice_u32` | 80 | 64 | 80 | 32 | 72 |
| `algo/map/map.h` | `algo_map` | 80 | 80 | 80 | 40 | 72 |
| `algo/reverse/reverse.h` | `algo_reverse_slice_u32` | 160 | 152 | 144 | 104 | 136 |
| `algo/search/search.h` | `algo_binary_search_slice_u32` | 184 | 168 | 208 | 136 | 104 |
| `algo/sort/sort.h` | `algo_sort_slice_u32` | 272 | 264 | 256 | 232 | 232 |
| `algo/unique/unique.h` | `algo_unique_slice_u32` | 120 | 112 | 112 | 68 | 104 |
| `core/arena.h` | `arena_alloc_aligned_zero` | 128 | 96 | 128 | 32 | 56 |
| `core/memory.h` | `mem_swap` | 112 | 104 | 96 | 80 | 104 |
| `core/pool.h` | `pool_init` | 144 | 112 | 144 | 36 | 56 |
| `core/primitives/bits.h` | `bits_insert` | 32 | 24 | 32 | 24 | 24 |
| `core/primitives/checked.h` | `checked_mul_i64` | 56 | 36 | 16 | 36 | 48 |
| `core/primitives/compare.h` | `algo_cmp_f64` | 40 | 24 | 32 | 24 | 24 |
| `core/primitives/contract.h` | `contract_fail_` | 32 | 16 | 48 | 16 | 16 |
| `core/primitives/ptr.h` | `ptr_align_down` | 72 | 48 | 64 | 0 | 40 |
| `core/primitives/saturating.h` | `saturating_mul_i64` | 40 | 32 | 32 | 32 | 32 |
| `core/region.h` | `lifetime_assert_valid` | 48 | 40 | 32 | 16 | 40 |
| `core/slice.h` | `bytes_take` | 40 | 40 | 64 | 40 | 32 |
| `data/array.h` | `array_u32_8_from_ptr` | 56 | 48 | 48 | 48 | 80 |
| `data/bitset.h` | `bitset_or` | 64 | 68 | 80 | 40 | 48 |
| `data/convenience/dynstring.h` | `dynstring_append_fmt` | 116 | 108 | 160 | 72 | 76 |
| `data/convenience/dynvec.h` | `dynvec_u32_extend` | 48 | 40 | 48 | 40 | 32 |
| `data/convenience/smallvec.h` | `smallvec_u32_insert` | 152 | 128 | 160 | 64 | 80 |
| `data/deque/deque.h` | `deque_u32_swap` | 80 | 72 | 64 | 48 | 72 |
| `data/hashmap/hashmap.h` | `hashmap_insert` | 216 | 212 | 240 | 212 | 248 |
| `data/hashmap/hashmap_fmt.h` | `hashmap_to_stringbuf` | 112 | 104 | 160 | 100 | 92 |
| `data/hashmap/hashmap_range.h` | `hashmap_collect_keys` | 104 | 96 | 80 | 64 | 48 |
| `data/priority_queue.h` | `pq_remove_at` | 256 | 240 | 288 | 156 | 160 |
| `data/queue.h` | `queue_u32_peek_option` | 64 | 56 | 80 | 40 | 48 |
| `data/range.h` | `option_isize_expect` | 48 | 40 | 48 | 40 | 40 |
| `data/stack.h` | `stack_u32_init` | 80 | 72 | 80 | 32 | 48 |
| `data/stringbuf.h` | `stringbuf_init_arena` | 128 | 104 | 112 | 44 | 48 |
| `data/vec/vec.h` | `vec_u32_arena_alloc` | 120 | 96 | 128 | 60 | 56 |
| `data/vec/vec_fmt.h` | `vec_u32_to_stringbuf` | 84 | 68 | 144 | 68 | 68 |
| `data/vec/vec_range.h` | `vec_u32_extend_from_range` | 96 | 88 | 80 | 64 | 80 |
| `semantics/borrow.h` | `borrowed_str_slice` | 56 | 56 | 64 | 56 | 40 |
| `semantics/diag.h` | `diag_render` | 72 | 72 | 64 | 72 | 72 |
| `semantics/error.h` | `error_code` | 4 | 0 | 0 | 0 | 0 |
| `semantics/option/option.h` | `option_u32_expect` | 48 | 40 | 48 | 40 | 40 |
| `semantics/result/result.h` | `result_u32_Error_and_then` | 48 | 40 | 48 | 40 | 40 |
| `util/crc.h` | `crc64_xz` | 64 | 36 | 32 | 36 | 48 |
| `util/file.h` | `file_write_all_atomic` | 608 | 600 | 592 | 576 | 592 |
| `util/log/log.h` | `log_msg` | 96 | 88 | 176 | 88 | 64 |
| `util/parse.h` | `parse_f32` | 72 | 56 | 64 | 40 | 56 |
| `util/random.h` | `random_f64_range` | 120 | 104 | 112 | 80 | 88 |
| `util/str/intern.h` | `intern_pool_init` | 232 | 208 | 240 | 160 | 136 |
| `util/str/str.h` | `cstr_alloc_concat` | 88 | 80 | 80 | 40 | 72 |
| `util/str/str_join.h` | `cstr_alloc_join` | 176 | 168 | 176 | 116 | 160 |
| `util/str/str_split.h` | `str_split_keep_empty` | 112 | 104 | 128 | 72 | 80 |
| `util/str/str_view.h` | `str_to_cstr` | 80 | 72 | 96 | 56 | 40 |
| Option<usize>, shared | `option_usize_expect` | 48 | 40 | 48 | 40 | 40 |
| Result<_Bool, Error>, shared | `result__Bool_Error_expect` | 48 | 40 | 64 | 32 | 40 |
| Result<str_t, Error>, shared | `result_str_t_Error_map` | 64 | 56 | 48 | 56 | 48 |
| Result<usize, Error>, shared | `result_usize_Error_and_then` | 48 | 40 | 48 | 40 | 40 |

The pins (`tools/stack/pins.txt`) have all twelve settings. Each function's own
figure, with its frame and the way down, is in the artifact `stack-use` of the
job's run.

## How it is measured

- **The units are those of the code size** (`docs/code-size.md`, "What is
  measured"): each header alone, a generic module instantiated for `u32`, every
  function kept, for the same three targets, at `-Os` and `-O2`, as shipped
  (`NDEBUG`) and with the run-time checks off (`CANON_NO_REQUIRE`).
- **What a function needs** is its frame and those of the functions that it
  calls in turn, the deepest way down, from GCC's `-fcallgraph-info=su`. It is
  an upper bound: where a call is the last thing a function does, its frame is
  gone before the other begins, and both are counted.
- **Another compiler, level or type gives other figures.** An element larger
  than `u32` takes more where a function returns it or keeps one: the hash map's
  insert keeps two entries. In your build, GCC's `-fstack-usage` says what each
  frame is.
- **Each figure is pinned.** One that moves fails the job, and is pinned again
  with the change that moves it.
