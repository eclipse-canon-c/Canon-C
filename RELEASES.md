# Release Clarification

Early CANON-C releases document the evolution of the project
and may describe modules that were later reclassified or removed.

These releases should be read as:
- Historical snapshots
- Design exploration
- Progressive narrowing toward a canonical core

The semantic freeze begins with v2.0.0, which is not yet released. From
that release on, a change that breaks a program written for it needs a new
major version. Until then, names, signatures and behaviour on `master` may
still change; "Since v1.3.0" below lists what has. Releases already
published are never changed.

No released code has been retroactively changed: only documentation and
classification have been clarified.

## Release plan: v2.0.0

The next release is v2.0.0, the project's first at the Eclipse Foundation,
planned for the first half of 2027. The date may move; the conditions below
do not.

It is a major release because a program written for v1.3.0 has names to
change ("Since v1.3.0", below), and a breaking change asks for one
(`CONTRIBUTING.md`). It is also the first under the MIT License: v1.3.0 is
under MPL-2.0, all but six files of it.

**Before it:**

- [ ] The Eclipse Foundation's progress review 2027.01 has passed, after
      which the project may release for a year, and the licence the
      Foundation records for the project agrees with `LICENSE`.
- [ ] Every file carries its copyright and licence notice.
- [x] `algo/` and `util/` have been reviewed function by function against
      what their comments promise (VERIFY-328, VERIFY-339). `algo/`'s
      contracts are proved since, and those that 82 of `util/`'s 99 functions
      have, but for the goals pinned (VERIFY-370 to VERIFY-406); CBMC checks
      all 99 (VERIFY-389).
- [x] "Since v1.3.0" is complete: each change a program has to follow, and
      what to write instead (VERIFY-409). `tools/since/since.py` compares the
      headers with v1.3.0's names on every push, and asks this page for each
      that is gone or takes other arguments.
- [ ] A release candidate, `v2.0.0-rc1`, has been out for at least four
      weeks, and every report on it has an answer.
- [ ] Every workflow that a push runs passes on the commit released, and
      `23 · Mutation tests`, run by hand on it, finds no change to a header
      that the tests miss and `tools/mutation/left.txt` does not explain.

**With it:** the semantic freeze begins, as said above; the tagged sources
on GitHub, labelled as incubating, as the Foundation asks of a project in
that phase; a software bill of materials (SBOM); and the state of its
checks, `docs/status.md` at that commit.

**After it:** a CMake target to link, with `find_package` and a pkg-config
file, then the package managers (`docs/for-future.md`), and the
certification package (issue #15).

A change to this plan is made here and announced on the project's mailing
list, [canon-c-dev](https://accounts.eclipse.org/mailing-list/canon-c-dev).

## Since v1.3.0

Changes on `master` that a caller of v1.3.0 can observe; v1.3.0 itself is
not changed.

### Names and files to change

| in v1.3.0 | now |
|---|---|
| `core/primitives/limits.h` | the types' limits are in `core/primitives/types.h`, the sizes, alignments and capacities in `core/primitives/sizes.h`, the pointer tags' constants in `core/primitives/ptr.h` (VERIFY-140) |
| `util/time.h` | `util/stopwatch.h` (VERIFY-143) |
| `canon_vec_T`, `canon_deque_T`, `canon_stack_T`, `canon_queue_T`, and their functions | `vec_T`, `deque_T`, `stack_T`, `queue_T`: `canon_vec_int_push` is `vec_int_push` |
| `hm_key_t`, `hm_val_t`, and `hashmap_decl.h`'s `hm_decl_key_t`, `hm_decl_val_t` | `hashmap_key_t`, `hashmap_val_t`, or with the map's own prefix where it has one: `option_hm_val_t` is `option_hashmap_val_t` (VERIFY-054) |
| `u8 buf[hashmap_buffer_size(n)]`, given to `hashmap_init` | `hashmap_slot buf[n]`, given as `bytes_from(buf, sizeof(buf))`: a buffer that is not aligned for its slots is refused with `ERR_INVALID_ARG` (VERIFY-054) |
| the field `data` of a `smallvec_T` | `smallvec_T_data(&v)`: the field is null while the elements are inline (VERIFY-053) |
| a function given to `canon_vec_T_to_stringbuf_cb`, `void f(StringBuf*, T)` | `bool f(StringBuf*, T)`, false where its text did not fit, given to `vec_T_to_stringbuf_cb`; this and `vec_T_to_stringbuf` return a `bool` too (VERIFY-042) |
| `CANON_C_DEFINE_OPTION`, `CANON_C_DEFINE_RESULT` | `CANON_OPTION`, `CANON_RESULT` |
| `CANON_OPTION(usize)` beside `data/bitset.h`, `util/str/str_view.h`, `algo/find/find.h` or `algo/search/search.h`, `CANON_RESULT(usize, Error)` beside `util/str/str_split.h`, `CANON_RESULT(str_t, Error)` beside `util/file.h` or `util/str/intern.h` | nothing: the header makes it. A program that makes it first defines `CANON_OPTION_USIZE_DEFINED`, `CANON_RESULT_USIZE_ERROR_DEFINED` or `CANON_RESULT_STR_T_ERROR_DEFINED` too |
| `SCOPE_DEFER { cleanup; }`, `defer { cleanup; }` | `DEFER(cleanup) { body }`. The old form ran the cleanup where it stood; this one runs it after the body, but not if a `break`, a `return` or a `goto` leaves the body (`core/scope.h`) |
| `REGION_SCOPE(r)` | `region_begin(&r)` and `region_end(&r)` (`core/region.h` says why) |
| `CANON_PANIC(msg)`, defined by the program | a handler, installed by `contract_set_handler()`: a panic is a failed contract |
| a `const` object given to a function that returns a writable view: `arena_as_bytes`, `arena_buffer_bytes`, `arena_free_bytes`, `pool_as_bytes`, `pool_reserved_bytes`, `bitset_as_bytes`, `pq_as_bytes`, `pq_T_as_bytes`, `stringbuf_as_bytes`, `stringbuf_buffer_bytes`, `pool_get` | the read-only view: the same name with `_cbytes` for `_bytes`, and `pool_get_const` (API-001) |
| `str_len`, `str_compare`, `str_ncompare`, `str_equals`, `str_copy_into`, `str_concat_into`, `str_alloc_copy`, `str_alloc_concat`, `str_alloc_sub`, `str_alloc_join`, `str_join`, `str_free`, `str_trim_char_inplace`, `str_trim_whitespace_inplace` | `cstr_` in place of `str_`, and `cstr_equal` for `str_equals`: a C string's functions all begin so (API-003). `str_compare` and `str_join` are functions on `str_t` now, and do not take a C string |
| `str_view_t` and its functions | `str_t`, `core/slice.h`'s, and the functions of the next table (API-003) |
| `str_split(line, ',', parts, n)` into `const char* parts[n]`, a count | `str_split(str_from_cstr(line), ',', parts, n)` into `str_t parts[n]`, a `result_usize_Error`: each part with its length, and an error where there are more than `n`, which it left out. `str_split_keep_empty` the same (API-003) |
| `str_split_to_parts`, `str_rejoin` | `str_split`, then `str_to_cstr` for a part wanted as a C string, or `str_join` of the parts, which makes an empty text of an empty one, where `str_rejoin` returned false (API-003) |
| `file_read_all_arena(path, &arena)`, an `option_charp` | the same call, a `result_str_t_Error`: the text with its length, or why there is none (API-003) |
| `file_read_all(path, &scratch)` | `file_read_all_arena`, and `cstr_alloc_copy` of its text if it has to be on the heap (API-003) |
| `util/str/str.h`, included by `util/file.h` and `util/str/intern.h` | neither includes it now: a program that calls its functions does |
| `file_write_all(path, text)`, `file_write_all_atomic(path, text)` | `text` is a `str_t`: `str_from_cstr(text)` for a C string (API-003) |
| `intern_string(&pool, name)`, a `str_view_t`, null if it failed | `intern_string(&pool, str_from_cstr(name))`, a `result_str_t_Error` (API-003) |
| `LOG_INFO`, `LOG_WARN`, `LOG_ERROR` given to `log_msg` and the others | `LOG_LEVEL_INFO`, `LOG_LEVEL_WARN`, `LOG_LEVEL_ERROR` (API-003). The macros `LOG_INFO(msg)` and the like keep their names; `LOG_INFO_MSG`, `LOG_WARN_MSG` and `LOG_ERROR_MSG` are these, without `_MSG` |
| `algo_map(…, fn)`, `algo_map_inplace(…, fn)`, `ALGO_MAP_TYPED(…, fn)`, `ALGO_MAP_INPLACE_TYPED(…, fn)`, `algo_map_slice_T_U(…, fn)`, `algo_map_inplace_slice_T(…, fn)` | the same with a context last, `…, fn, NULL)`, and `fn` with a last parameter more, `void* ctx` (API-004) |
| `DEFINE_ALGO_MAP_CROSS(T, U)`, `DEFINE_ALGO_MAP_INPLACE_ONLY(T)` | `DEFINE_ALGO_MAP(T, U)`, `DEFINE_ALGO_MAP_INPLACE(T)`. `DEFINE_ALGO_MAP` no longer makes `algo_map_inplace_slice_T`: a program that calls it adds the second macro (API-004) |
| `algo_find_index_slice_T(…)`, `algo_find_sorted(…)`, `ALGO_FIND_SORTED_TYPED(…)`, `algo_find_sorted_slice_T(…)`, `CANON_USIZE_MAX` if there is none | an `option_usize`: `option_usize_unwrap_or(…, CANON_USIZE_MAX)` gives the old value (API-004) |
| `r = ALGO_FOLD_RESULT(acc, a, n, T, fn, ctx);`, `r = ALGO_FOLD_RESULT_VEC(acc, v, T, fn, ctx);` | `ALGO_FOLD_RESULT(acc, a, n, T, fn, ctx, r);`, `ALGO_FOLD_RESULT_VEC(acc, v, T, fn, ctx, r);`, as they were with `CANON_NO_GNU_EXTENSIONS` (API-004) |
| a function given to one of `algo/`'s `_TYPED` macros with the element's own type, `int cmp(const int*, const int*, void*)` | one of the type the generic function takes, `int cmp(const void*, const void*, void*)`: the macros cast it, and calling it so was undefined (API-004) |
| an array given to one of `algo/`'s `_TYPED` macros with the name of another type, `ALGO_SORT_TYPED(longs, n, int, cmp, NULL)` | the name of the array's own type: the compiler compares the two, and warns of the call or refuses it. It compiled, and read and wrote by the size of the type named (VERIFY-339) |
| `ALGO_SORT_SWAP_BUF_SIZE`, `ALGO_REVERSE_SWAP_BUF_SIZE`, defined by the program | nothing: an element may have any size (VERIFY-339) |
| `CANON_MEM_SWAP_MAX`, 256 where the program does not define it, and the most that `mem_swap` takes | 64, the bytes of its buffer: `mem_swap` takes any size, and what is larger goes byte by byte (VERIFY-428) |
| `CANON_NO_DEFER_ALIAS`, `CANON_RESULT_MANGLE_CHECK`, defined by the program | nothing: no header asks for them |
| `pq_parent`, `pq_left_child`, `pq_right_child`, `pq_swap`, `pq_sift_up`, `pq_sift_down`, `algo_sort_swap`, `algo_insertion_sort_range`, `algo_merge`, `algo_merge_sort_range`, `algo_lower_bound_impl` | nothing: they were the library's own helpers |

What `str_view_t`'s functions are on a `str_t`:

| `util/str/str_view.h` in v1.3.0 | now |
|---|---|
| `str_view_from(s)`, `str_view_from_len(p, n)` | `str_from_cstr(s)`, `str_from(p, n)`: the second refuses a null `p` with an `n` |
| `str_view_null()`, `str_view_empty()` | `str_empty()`, whose pointer is null |
| `str_view_len(v)`, `str_view_is_null(v)` | `v.len`, `v.ptr == NULL` |
| `str_view_is_empty(v)`, `str_view_has_data(v)` | `str_is_empty(v)`, `!str_is_empty(v)` |
| `str_view_equals(a, b)`, `str_view_compare(a, b)` | `str_equal(a, b)`, `str_compare(a, b)` |
| `str_view_starts_with(v, p)`, `str_view_ends_with(v, p)` | `str_starts_with(v, p)`, `str_ends_with(v, p)` |
| `str_view_equals_cstr(v, s)`, `str_view_starts_with_cstr(v, s)`, `str_view_ends_with_cstr(v, s)` | `str_equal(v, str_from_cstr(s))`, and the like |
| `str_view_sub(v, start, n)`, `str_view_prefix(v, n)` | `str_take(str_skip(v, start), n)`, `str_take(v, n)` |
| `str_view_suffix(v, n)`, `n` at most `v.len` | `str_skip(v, v.len - n)` |
| `str_view_find_char(v, c)`, `v.len` if there is none | `str_find_char(v, c)`, an `option_usize`: `option_usize_unwrap_or(…, v.len)` gives the old value |
| `str_view_contains_char(v, c)` | `option_usize_is_some(str_find_char(v, c))` |
| `str_view_to_cstr(v, buf, size)` | `str_to_cstr(buf, size, v)` |

Checked on 2026-12-31 with v1.3.0's own 51 test programs, these names
changed in them (and in one a call of an internal function): 38 pass on
`master`; twelve fail, each only where it expects a behaviour that these
tables or the next list say has changed; the last tests `SCOPE_DEFER`
itself.

### Behaviour

Each with its record, or with its date if it is older than the records.

- **`semantics/diag.h`** has `diag_render` and `diag_render_frame`: the
  chain, or one frame of it, as text in a buffer (2026-04-09).
- **`deque_T`, `queue_T` and `stack_T`** have the two other ways to add that
  `vec_T` had: one that returns a `bool`, as `deque_T_try_push_back` and
  `queue_T_try_enqueue` do, and one whose room is a contract alone,
  `deque_T_push_back_unchecked` and the like (2026-04-19).
- **`core/primitives/ptr.h`'s `ptr_diff` and `ptr_span`** refuse a null
  pointer (2026-04-22).
- **`core/primitives/checked.h`** has `checked_div` and `checked_mod`, for
  `usize`, `isize` and `u8` to `u64`: false for a division by zero, and for
  `CANON_ISIZE_MIN` by -1 (2026-04-27).
- **`mem_alloc_array`, `arena_alloc_array` and `arena_alloc_array_zero`**
  return `NULL` for a count whose bytes pass `usize`. They returned a block
  too small for it (2026-05-08, 2026-07-02).
- **A build with `CANON_LIFETIME=debug`** is new, and with it
  `core/primitives/lifetime.h`: arenas, pools, regions and the containers,
  all but `data/array.h`'s, hold the ID of a lifetime. A borrow made by
  `borrowed_str_from_lifetime`, or by one of the three like it, holds it
  too, and reading that borrow after its owner was reset, closed, or has
  moved what it held is a failed contract. `bitset_close` and
  `stringbuf_close` end a lifetime. In other builds nothing is held, nor
  checked (OWN-001 to OWN-004).
- **`arena_try_alloc` and `arena_try_alloc_aligned`** return false for a
  null `out`, where they returned true (2026-05-23).
- **`core/pool.h`'s `pool_init`** counts its slots from where the arena's
  block begins. It counted them from the arena's mark, before the padding: a
  pool made after an allocation of one byte gave out slots at odd addresses
  (2026-05-28).
- **A platform that the library cannot serve** is refused by the compiler:
  in `core/primitives/types.h` one without C99's exact-width integers, or
  whose `float` is not 4 bytes or `double` not 8, as AVR's GCC has it
  without `-mdouble=64`; and in `core/primitives/sizes.h`, and so in each
  header that needs it, one whose `size_t` has less than 32 bits
  (2026-06-11).
- **`data/bitset.h`'s `bitset_init`** refuses a capacity in the last 63 of
  `usize`, whose words it counted as none. A `Bitset` without words is
  empty: `bitset_set`, `bitset_clear`, `bitset_toggle` and `bitset_assign`
  do nothing to it, and `bitset_test` is false, where each read through the
  null pointer (VERIFY-020).
- **`data/range.h`** counts right in every range. `range_len` gave 0 from
  `-10` to `CANON_ISIZE_MAX`, whose span passes `isize`; `range_skip` by a
  count that does went backwards, or to the end. `range_make` refuses the
  step `CANON_ISIZE_MIN`; and `range_next` on a range that has ended is a
  failed contract in a release build too (VERIFY-028, VERIFY-029).
- **`vec_T_extend_from_range`** adds nothing and returns `ERR_OUT_OF_RANGE`
  where a value of the range does not fit in `T`. A `vec_u8` got 256 as 0
  (VERIFY-041).
- **`vec_T_to_stringbuf` and `vec_T_to_stringbuf_cb`** stop at the first
  element that does not fit, and return false. They left it out and went on,
  so that the text was wrong in the middle (VERIFY-042).
- **C23** compiles every header. `vec`, `deque`, `stack`, `queue`, the
  hashmap, `data/priority_queue.h` and `algo/fold` did not compile there,
  where `bool` is a keyword. `unreachable()` is the standard's own in C23,
  which checks nothing: `canon_unreachable()` is the library's at every
  standard (VERIFY-044).
- **`data/convenience/smallvec.h`**: a smallvec can be returned, copied and
  moved. Each held a pointer into the frame of the `smallvec_T_init` that
  had made it, so that using one at all was undefined.
  **`smallvec_T_as_vec`** gives a view whose length is the smallvec's, where
  it was 0 and showed none of its elements (VERIFY-053).
- **`data/convenience/dynvec.h`** refuses a count whose bytes pass `usize`,
  where the next `push` wrote past a block too small; and `extend` may be
  given the vector's own elements, as **`dynstring.h`**'s appends the
  string's own text: they read memory already freed. `dynstring_reserve` of
  an empty string ends it with a zero (VERIFY-053).
- **`data/hashmap/`** makes several maps in one file, and `hashmap_range.h`,
  with `HASHMAP_FOR_EACH`, compiles: neither did (VERIFY-054).
  `hashmap_remove` empties its slot in a full map too, which only the
  capacities 1 and 2 allow (VERIFY-056).
- **`ptr_range_in_range`** is false for a range that begins behind
  `region_end`, where it was true (VERIFY-059).
- **`algo_sort`** no longer calls itself (VERIFY-068).
- **`util/random.h`'s ranges** are what their names say. `random_i32_range`
  over the whole of `i32` gave `INT32_MIN` each time; `random_f32_range` and
  `random_f64_range` could give `max` itself, and infinity for a span that
  passes the type. A float range that is empty, or has an infinite end,
  gives `min`, as an empty one of integers did (VERIFY-072).
- **`file_write_all_atomic` on Windows** replaces a file that exists, where
  it returned `ERR_IO_FAILED` (VERIFY-074).
- **`-ffast-math`**, and any option that promises no NaN and no infinity, is
  refused by `core/primitives/compare.h`, which orders NaN, and by
  `util/random.h`. `CANON_ALLOW_FINITE_MATH` builds all the same
  (VERIFY-110).
- **A contract's handler that returns** is followed by `abort()`, where the
  program went on behind the check that had failed (VERIFY-163).
- **`ERR_EMPTY` (104)** is a new `Error`: a container holds no element to
  take or read. The pops of an empty container return it, where they
  returned `ERR_INVALID_STATE`: `vec`'s `pop` and `remove`, `deque`'s
  `pop_front` and `pop_back`, `stack`'s `pop` and `queue`'s `dequeue`
  (`docs/design-decisions.md`, API-002; VERIFY-173).
- **`util/file.h`'s `file_write_all` and `file_write_all_atomic`** return
  `ERR_NOT_FOUND` or `ERR_PERMISSION` where the C library's `errno` says
  so, and `ERR_IO_FAILED` otherwise, as before (API-002; VERIFY-173).
- **`core/slice.h`'s `bytes_equal` and `str_equal`** return true for two
  empty views wherever they point, where they returned false when one of
  the two pointers was null: `bytes_empty()` and `bytes_from(buf, 0)`,
  `str_empty()` and `str_from_cstr("")`. `semantics/borrow.h`'s
  `borrowed_str_eq`, which calls `str_equal`, follows (VERIFY-225).
- **`core/memory.h`'s `mem_equal_bytes`** does the same for `cbytes_t`:
  `cbytes_empty()` and `cbytes_from(buf, 0)` are equal, as its comment
  said; a null pointer with a length still equals no view at another
  pointer (VERIFY-226).
- **`core/primitives/checked.h`** uses GCC's `__builtin_add_overflow`,
  `__builtin_sub_overflow` and `__builtin_mul_overflow` from GCC 5, which
  added them, and its portable C under an older GCC, where it called
  them and they were not there; Clang keeps them. **`semantics/diag.h`**
  turns off `-Wformat-truncation` from GCC 7, which added the warning.
  NXP's GCC 4.9.4 for its e200 cores is such a GCC (VERIFY-284).
- **`semantics/diag.h`'s `diag_init`** names its first frame's first
  member in its initializer, where it wrote `{0}`: the same zeros, and
  GCC 4.9's `-Wmissing-braces` and `-Wmissing-field-initializers`, of
  `-Wall` and `-Wextra`, no longer warn wherever `diag.h` is included.
  What GCC before 7 still warns of, an address a caller passes to a
  macro that compares it with NULL: `docs/architectures.md`, the e200
  (VERIFY-285).
- **`core/primitives/saturating.h`** is new: `saturating_add_T`,
  `saturating_sub_T` and `saturating_mul_T` for each `T` of `u8`, `u16`,
  `u32`, `u64`, `usize`, `i8`, `i16`, `i32`, `i64` and `isize`, the exact
  result clamped to the type's range. Tier 0: it includes `types.h` alone
  (VERIFY-311). `saturating_mul_usize` and `saturating_mul_isize`
  multiply in the type twice as wide where the pointer width has 32 bits
  or fewer (VERIFY-314): at the MSP430's large model, TI's GCC 9.3.1
  compiled the comparison with a quotient into an overflow check that
  never fires, and no product saturated (VERIFY-313); on LEON3, Ubuntu's
  QEMU 8.2.2 divides by a negative SDIV divisor as if it were unsigned.
  Its test fails at RX at `-O2` and `-O3`, pinned: GCC 13.3 miscompiles
  the test's reference, not the header (`docs/verification.md`).
- **`util/crc.h`** is new: thirteen standard CRCs, each named by its
  entry in the CRC catalogue (reveng.sourceforge.io/crc-catalogue):
  AUTOSAR's seven, `crc8_sae_j1850`, `crc8_autosar`, `crc16_ibm_3740`,
  `crc16_arc`, `crc32_iso_hdlc`, `crc32_autosar` and `crc64_xz`, and six
  that Zephyr's `sys/crc.h` computes, `crc7_mmc`, `crc8_smbus`,
  `crc16_xmodem`, `crc16_kermit`, `crc16_modbus` and `crc32_iscsi`. Each
  has a one-shot function and an `_update` that continues it over data in
  pieces; each is computed bit by bit, with no table, and tested against
  the catalogue's check value and residue, and AUTOSAR's seven against
  the results AUTOSAR's specification publishes (VERIFY-317, the author's
  choices of 2026-12-21).
- **`util/file.h`'s writes** return `ERR_IO_FAILED` where only closing the
  file reports that its content was not stored, as on a full disk. They
  returned Ok, and `file_write_all_atomic` had by then put the empty or cut
  temporary file in the good one's place (VERIFY-328).
- **`util/file.h`'s reads** give the whole of a file or stream, or an error.
  A pipe longer than the arena's space was cut to it; one was not read at
  all where the arena's next allocation needed padding; and a file longer
  than a `long` counts, 2 GB on Windows, was read as `""`. A read that fails
  gives the arena's space back (VERIFY-328).
- **`util/random.h`'s `random_seed`** starts where PCG's own C library
  does, `pcg32_srandom_r`: a seed and a stream give the numbers PCG's author
  publishes for them, and no longer those of v1.3.0 (VERIFY-328, the author's
  choice of 2026-12-22).
- **`util/str/str.h`'s `cstr_alloc_sub`**, `str_alloc_sub` in v1.3.0, clamps
  any length to the rest of the string, `CANON_USIZE_MAX` too: where
  `start + len` passed `usize`, it returned None (VERIFY-328).
- **`util/str/intern.h`'s `intern_pool_init`** returns false for a capacity
  whose table's size passes `usize`, where it made a table too small for it,
  and where the arena has no room for the empty string, where it returned
  true without it (VERIFY-328).
- **`util/stopwatch.h` on Windows** measures an interval across the points
  where its counter times 10^9 passes 64 bits, every 31 minutes at 10 MHz.
  It came out as about 584 years (VERIFY-328).
- **`util/parse.h`'s `parse_i64` and `parse_u64`** read decimal, and hex
  after `0x`: a leading zero no longer means octal, so that "010" is ten,
  where it was eight, and "08" eight, where it was zero with an 8 left over.
  A number that the type cannot hold is `ERR_OVERFLOW`, where it was
  `ERR_PARSE_FAILED`, the error of a text that is no number (API-003,
  VERIFY-329).
- **`algo/map/map.h`'s `algo_map_slice_T_U`** maps the whole of its input:
  an output slice shorter than it is a failed contract, where as many
  elements were mapped as it had room for. `slice_T_take(input, n)` gives a
  part (API-004, VERIFY-330).
- **`algo/`'s generic functions** take a null pointer for an array of length
  0, as their slice functions do, and `algo_filter` one for an output with
  no room; each was a failed contract. A slice with a length and a null
  pointer, which `algo_any_slice_T`, `algo_all_slice_T` and map's two
  followed, is one now (API-004, VERIFY-330).
- **`algo_sort` and `algo_reverse`** take elements of any size. One over 256
  bytes was a failed contract, in `algo_sort` only where two elements had to
  be swapped, so that an array already in order hid it. `ALGO_REVERSE_TYPED`
  is a statement now, as `ALGO_SORT_TYPED` was (VERIFY-339).
- **`core/memory.h`'s `mem_swap`** takes two regions of any size; more than
  `CANON_MEM_SWAP_MAX` bytes was a failed contract. That is the size of the
  buffer that it keeps on the stack, 64 by default where it was 256, for the
  sorts, `algo_reverse` and the priority queue too: on a Cortex-M4 a push needs
  224 bytes of stack where it needed 416. A larger element is swapped byte by
  byte, which takes longer: a program that swaps elements of 65 to 256 bytes may
  define 256 again (VERIFY-428).
- **`algo_filter`** can filter an array in place, as `algo_filter_slice_T`
  could: its contract failed at the first element that stays where it is
  (VERIFY-339).
- **`ALGO_FOLD` and `ALGO_FOLD_RESULT`** evaluate the array and the context
  once, and the second its last argument once, where they did for each
  element (VERIFY-339).
- **`algo/`'s `X.h` after its `X_decl.h`** in one file, `sort.h` after
  `sort_decl.h` for one, adds its macros and slice functions to the functions
  declared. In that order the two did not compile (VERIFY-339).
- **C++17 and later** can include every public header, by the same names and
  with the same behaviour; there is no C++ library on top (API-005). In
  v1.3.0, `core/memory.h` and what includes it, and `vec`, `deque` and the
  hashmap, did not compile as C++. A container or a Result of a type whose
  copies are not bytes, `std::string` for one, does not (VERIFY-335).
- **`data/convenience/dynvec.h`'s `push`, `insert` and `extend`** are
  `static inline`, as its other functions are: with GCC and Clang at
  `-Wall`, a program was warned of each of the three it did not call
  (VERIFY-336).
- **`data/range.h`'s `RANGE_FOR`** compiles with GCC and Clang at C99, C11
  and C17, where it needed their GNU modes, C23 or
  `CANON_NO_GNU_EXTENSIONS`; with a C compiler that is neither, it does
  without that macro what it did with it (VERIFY-335).
- **`data/hashmap/hashmap.h`'s `hashmap_insert`** gives a key the map has
  its new value, and returns `Ok(false)`, where the map is at its load
  limit too; there it returned `ERR_CAPACITY_EXCEEDED` and changed
  nothing. A new key is refused there, as before (VERIFY-356).
- **`core/region.h`'s `region_begin`**, in a build with
  `CANON_LIFETIME=debug`, gives the Region another ID each time it opens it,
  where it gave its address: a borrow from before `region_end` fails
  `region_assert_borrow_valid` from then on, though the Region be open again.
  In other builds the ID is the address as before, and the header says what
  that lets pass. No lifetime ID of a debug build is given twice (OWN-004,
  VERIFY-384).
- **`core/pool.h`'s `pool_reset`** empties the pool and leaves the arena as it
  is. It rolled the arena back to the pool's start, and so released whatever
  had been allocated after `pool_init`, another pool too. To give the region
  back, roll the arena back with `arena_reset_to` to a mark taken before
  `pool_init`. `pool_reset_secure` zeroes the pool's whole region, where it
  zeroed the slots then in use (VERIFY-385).
- **`core/pool.h`'s `pool_alloc`, `pool_get`, the byte views and the resets**
  check that the arena still holds the pool's region: after an `arena_reset`,
  or an `arena_reset_to` below the pool's end, each is a failed contract, where
  they gave out memory that others may have (VERIFY-385).
- **`core/arena.h`'s `arena_alloc_type`, `arena_alloc_array` and their `_zero`
  forms** align the block for the type, where a type aligned more strictly than
  `CANON_DEFAULT_ALIGN` got that. **`pool_init_type`** refuses such a type at
  compile time (VERIFY-385).
- **`core/region.h`'s `region_end`** calls a hook that another hook registers
  while it runs, next, where it was dropped without a word; and a hook that
  leaves by `longjmp` is not called a second time by the next `region_end`
  (VERIFY-385).
- **`semantics/diag.h`'s `diag_push`**, on a full chain, keeps the first frame,
  the root cause, and drops the one after it, where it dropped the first
  (VERIFY-385).
- **`data/bitset.h`'s `bitset_or`** drops the bits of a larger set that have no
  place in the smaller one. They stayed in its last word, and `bitset_count`,
  `bitset_is_full`, `bitset_is_empty` and `bitset_find_last` counted them
  (VERIFY-385).
- **`data/priority_queue.h`'s `pq_init`** refuses a capacity whose bytes pass
  `usize`, as `deque_T_init` and `bitset_init` do (VERIFY-385).
- **`data/convenience/dynstring.h`'s `dynstring_append_fmt`** takes the string's
  own text as an argument, with room for the result and without; with room it
  gave wrong text. It keeps one byte more of room than the text needs. The other
  appends may take text that an earlier `truncate` cut off (VERIFY-385).
- **`dynstring.h` and `dynvec.h`** grow to what is asked for where the heap has
  no room for the double, where they failed (VERIFY-385).
- **`data/convenience/smallvec.h`'s `smallvec_T_free`** leaves the vector its
  arena. It lost it, and the next spill was a `malloc` that nobody freed
  (VERIFY-385).
- **`data/hashmap/hashmap_fmt.h`** can be included once for each map, as
  `hashmap.h` can; the second time it made nothing (VERIFY-385).
- **`RANGE_FOR` in C++** counts in any variable, `a[0]` or `*p` too
  (VERIFY-385).
- **The Options and Results of `bool`** work in the containers, `algo_find` and
  the `TRY` macros at C99 to C17, where `bool` is a macro and the names did not
  meet (VERIFY-385).
- **A program that renames an Option**, by `option_mangle.h`'s macros, gets it
  under its new name from the containers and `algo_find` too. They wrote the
  default names, and did not compile (VERIFY-385).
- **`algo_equal_range`** may be given a key that lies in its output, and
  **`ALGO_FOLD_RESULT`** gives `Ok(true)` for a fold that ends, as
  `algo_fold_result_slice_T` does, where it gave the callback's last `Ok`
  (VERIFY-385).
- **`util/file.h`'s `file_read_all_arena`** asks a file for no size first: a file
  under Linux's `/proc` read as `""`. **`file_write_all_atomic`** removes nothing
  if it cannot open its temporary file: it deleted whatever had that name
  (VERIFY-385).
- **`util/str/str.h`'s `cstr_concat_into`** may be given its output as the first
  string, to append. Any other overlap is a failed contract there, and in
  `str_join` and `cstr_join`, where the text came out wrong. `cstr_alloc_concat`
  and `cstr_alloc_join` return None for a length that passes `usize`
  (VERIFY-385).
- **`util/random.h`** refuses a `Random` that `random_seed` never saw: zeroed, it
  gave 0 for ever (VERIFY-385).
- **`util/stopwatch.h`** defines `_POSIX_C_SOURCE` only under a strict
  `-std=c99` in a file that asked for nothing, where it did in each file that
  included it first, and hid functions of the system from the rest of it. Where
  `clock_gettime` cannot be had it says so (VERIFY-385).
- **`core/primitives/ptr.h`'s `align_padding` and `ptr_align_padding`** refuse an
  alignment that is no power of two, and **`core/primitives/sizes.h`** such a
  `CANON_DEFAULT_ALIGN`, and a limit of 0, at compile time (VERIFY-385).
- **Functions that take a format** tell the compiler so, and GCC and Clang warn
  of an argument that does not fit it: `stringbuf_append_fmt`,
  `dynstring_append_fmt`, `log_fmt`, `log_fmt_to` and the two that take a
  `va_list` (VERIFY-385).
- **`static_require` at C99** refuses a condition that is no constant, inside a
  function too, where it passed. With MISRA C:2012's checkers it is rule 2.4's
  now, and not 2.3's (VERIFY-385).
- **`core/memory.h`'s `mem_secure_zero`** never calls `memset_s`
  (VERIFY-385).
- **In a build with `CANON_LIFETIME=debug`** a borrow is checked also by
  `borrowed_slice_T_at`, `borrowed_str_eq` and `borrowed_bytes_eq`, and is stale
  after an `arena_reset_secure` of an arena already empty and after a
  `shrink_to_fit` that gives room back, moved or not (VERIFY-385).
- **A contract of `vec.h` or `deque.h` that fails names its function**, as
  every other's does: `vec_int_push_unchecked: vector is full`, where the
  message named the macro that makes the name,
  `MANGLE_VEC_PUSH_UNCHECKED(int)` (VERIFY-386).
- **`data/stringbuf.h`** compiles without a C library (`CANON_FREESTANDING`):
  all of it but `stringbuf_append_fmt` and `stringbuf_append_fmt_va`, which
  need `vsnprintf`. `data/vec/vec_fmt.h` and `data/hashmap/hashmap_fmt.h`,
  which call them, say so there with an `#error`, where the compiler named
  `<stdio.h>` missing (VERIFY-395, the author's choice of 2026-12-30).
- **`core/primitives/checked.h`** has `checked_add_i64`, `checked_sub_i64`,
  `checked_mul_i64`, `checked_div_i64` and `checked_mod_i64`: the five
  operations at `i64`, on every target; of the signed types only `isize` had
  them (VERIFY-399, the author's choice of 2026-12-30).
- **`core/slice.h`** has `cbytes_is_empty`, `cbytes_at`, `cbytes_slice`,
  `cbytes_take` and `cbytes_skip`: what `bytes_t` has, for the view that is
  only read (VERIFY-400, the author's choice of 2026-12-30). Two such
  views are compared with `mem_equal_bytes` (`core/memory.h`), as before.
- **`util/parse.h`** has `parse_f32`. An `f32` was read by `parse_f64` and a
  conversion, which C leaves undefined where the number is too large for an
  `f32`. A narrower integer is still read by `parse_i64` or `parse_u64`, and
  compared with its range: the header shows how (VERIFY-445, the author's choice
  of 2027-01-01).
