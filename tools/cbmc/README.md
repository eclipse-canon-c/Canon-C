# CBMC: core/primitives/'s, core/memory.h's, core/arena.h's, core/pool.h's, core/region.h's, core/slice.h's and core/ownership.h's functions, and those of data/ and semantics/ whose goals WP leaves unproved

Frama-C's WP proves the contracts of `core/primitives/`, and CBMC, the
bounded model checker, checks the same functions by another method: it
turns a claim about C code into a SAT problem, bit for bit, over every
value of its inputs, and decides it. `18 · CBMC` runs it on each function
of its seven headers that have functions, and of `core/memory.h`,
`core/arena.h`, `core/pool.h`, `core/region.h`, `core/slice.h` and
`core/ownership.h`, a harness for each (VERIFY-214 to VERIFY-222,
VERIFY-227, VERIFY-228; `saturating.h`, VERIFY-311). From '87 on, where WP is weakest: the functions
whose goals a proof job leaves unproved, not a header's every function:
the vector's six at `int` (VERIFY-259), Option's six and Result's five
combinators, each goal a call through a callback (VERIFY-260), the
bitset's twelve (VERIFY-261; ten since VERIFY-444), and the nine left in five headers: the
hashmap's mask, array.h's three at `(int, 8)`, borrow.h's two
equalities, vec_fmt.h's callback formatter and the priority queue's
`pq_cmp_` (VERIFY-262). Nine more, whose goals are proved but whose answers no
contract states, stand beside them: the bitset's count, its first and last bit
and whether it is full, a borrowed string's cut, an array's length and its size
(VERIFY-431); and since VERIFY-444 the bitset's next bit, whose goals are proved too. Every goal WP leaves of its own in `data/` and
`semantics/` is then in a function CBMC checks, at the type its proof job
proves; `cc-vec_struct`'s, the vector's at a struct type, at `int`, the
same macro body. Since VERIFY-369 so is each goal left in vec.h's
views and the priority queue's typed functions, which the -CC families
`vec_slice` and `pq` prove: `vec_int_as_bytes`, and six of the queue's 17.

Since VERIFY-387 it also checks the three containers that grow in the heap,
which no proof reads, for WP reasons weakly of allocated memory: every function
of `dynvec.h`, `smallvec.h` and `dynstring.h`; and since VERIFY-389 every
function of `util/`; since VERIFY-412 every function of `data/hashmap/`; and
since VERIFY-416 nine of the priority queue's, for its order.

| unit | header | what each harness asserts |
|------|--------|---------------------------|
| `bits.c` | `core/primitives/bits.h`, eighteen functions | what the function computes, bit by bit or byte by byte, from a statement written there, not from its `ensures` nor its code; for popcount, clz, ctz, ffs and fls, whose contracts give a range, the whole of it (VERIFY-214) |
| `checked.c` | `core/primitives/checked.h`, thirty-five functions | addition, subtraction and multiplication: true exactly when the exact result, computed in a type twice as wide, fits the type, and then that result stored; division and modulo: false exactly where C leaves the operation undefined (a zero divisor; for `isize` and `i64`, the least value by -1), with no division by zero or overflow on any input, the quotient and remainder then C's own (VERIFY-215; the five at `i64` VERIFY-399) |
| `saturating.c` | `core/primitives/saturating.h`, thirty functions | addition, subtraction and multiplication: the exact result, computed in a type twice as wide (64 bits for the types of 8 to 32 bits, 128 for the 64-bit ones, `usize` and `isize` among them at x86_64), clamped to the type's range: its maximum above it, its minimum (0 unsigned) below. One path, `portable`: the header has no builtin. The four 64-bit products' harnesses are not run: no solver tried decides them in minutes (`cbmc.py`'s `UNDECIDED`); the tests and WP hold them (VERIFY-311) |
| `compare.c` | `core/primitives/compare.h`, twenty-four comparators | which of -1, 0 and 1 each returns, for every pair of values, where its contract gives the range: the integers' order, ascending or descending; for `f32` and `f64` a NaN after every number and equal to a NaN, found by CBMC's own test of NaN, not by `x != x`, and -0.0 equal to 0.0, as IEEE 754 compares them; descending, the reverse (VERIFY-216) |
| `ptr.c` | `core/primitives/ptr.h`, twenty-one functions | an alignment by shifts, not by the masks of its code or contract: the least multiple at least a size or an address, the greatest at most, the least padding to one; an offset, a difference and a range by offsets in one object, not by the addresses its code compares; `NULL` where the function takes it; and that no contract of `ptr.h` fails where its `requires` hold, its handler failing the harness. Its pointers point into an object of any size below 2^56 bytes, the offsets CBMC models (VERIFY-217) |
| `contract.c` | `core/primitives/contract.h`, three functions | the default handler, its body that ships, not the loop the proofs build: it ends in `abort()` on every path and never returns; the handler in place after `contract_set_handler` is the one given, or for `NULL` the default handler in a hosted build and none in a freestanding one; `contract_fail_`, which every contract macro calls and the proofs build without, calls the handler in place once, with the arguments as given, then `abort()`, or in a freestanding build `__builtin_trap()`, and never returns, a handler that returns included (VERIFY-218) |
| `lifetime.c` | `core/primitives/lifetime.h`, `canon_lifetime_next_id_` | for every value of its counter, two calls in a row: never `REGION_ID_STATIC`; each id's lower half the count, one more a call, and its upper half the counter's, but where the count carries; and two ids, not one (VERIFY-384); at the three levels of the atomic ladder a GCC build reaches, with one thread (VERIFY-218) |
| `memory.c` | `core/memory.h`, twenty-seven functions | what `memory.h` says each does, not its code: a copy's bytes its source's, a move's too where they overlap, a fill's the value as a byte and no other byte written, a swap's each the other's; a comparison by the first byte that differs, as unsigned char; an alignment by shifts and remainders; an allocation `NULL` or an object of its size, its own, at offset 0, and its freeing; the `NULL` and empty cases; and a contract of `memory.h` failing exactly where a precondition it checks is broken. On ranges of up to 16 bytes at any offsets in one object or two (`mem_swap_buf`'s 8), an allocation's size any, `malloc` failing as it may (VERIFY-219) |
| `arena.c` | `core/arena.h`, twenty-three functions | what `arena.h` says each does, for any arena its invariant allows, its buffer at any address modulo 16: an allocation fits exactly when the offset, the padding that aligns its address and the size come to at most the capacity, as integers, and then starts at that aligned address, moves the offset past it and adds the padding to `padding_accum`, and otherwise gives `NULL` and leaves the arena; a reset empties the arena, a secure one zeroing every byte used and no other; a rollback moves the offset alone; the queries and views give the fields; the debug counters and the lifetime token; and a contract failing exactly where a precondition it checks is broken (VERIFY-220) |
| `pool.c` | `core/pool.h`, twenty-one functions | what `pool.h` says each does: `pool_init`, on any arena its invariant allows, its buffer at any address modulo 16, succeeds exactly when the slots, the size rounded up to `CANON_DEFAULT_ALIGN` as `mem_align` rounds it, times the count as `checked_mul` computes it, fit after the padding that aligns the arena's next address, and then reserves them at that aligned address, the arena's offset at their end, and otherwise leaves the pool and the arena as they were; an allocation hands out the next slot, at the region's start and the slots before it, or `NULL` for a full pool, a zeroing one with the slot's bytes 0 and no other byte changed; `pool_get` the slot at an index, `NULL` past those handed out; a reset empties the pool and reserves its region again, a secure one zeroing every byte handed out and no other; the queries and views give the fields and the bytes; the lifetime token; and a contract failing exactly where a precondition it checks is broken. `pool_init` for sizes up to 512 bytes and counts up to 32, and for either above `CANON_ARENA_MAX_SIZE`, which never fits; the others for any pool of up to 32 slots of up to 512 bytes, any of them handed out (VERIFY-221) |
| `region.c` | `core/region.h`, twelve functions | what `region.h` says each does, for any Region its invariant allows, open or closed, with no arena or one `arena_invariant` allows, and up to `REGION_MAX_CLEANUP` hooks, each slot empty or holding one of two hooks with any context: `region_begin` opens a Region, its id its address, or with `CANON_LIFETIME_DEBUG` the next of `lifetime.h`'s generator (VERIFY-384); `region_end` calls each hook below `num_hooks`, last first, with its context, clears its slot, resets the arena attached when it was called, whatever a hook stores, as `arena_reset` does, and leaves the Region closed, with no hook and no arena, its id kept; `region_attach_arena`, `region_register` and `region_set_parent` change what they say and nothing else; the queries give the fields, or what each says for `NULL`; `lifetime_assert_valid` and the `region_assert_` pair accept exactly the borrows they say are valid, the pair checking nothing under `NDEBUG` but with `CANON_STRICT`; and a contract failing exactly where a precondition it checks is broken (VERIFY-222) |
| `slice.c` | `core/slice.h`, forty-one functions: `bytes_t`'s, `cbytes_t`'s and `str_t`'s twenty-seven, and the fourteen `DEFINE_SLICE` generates, at an element type `elem` | what `slice.h` says each does, on views into objects of up to 16 bytes or 8 elements, at any offset and of any length that fits: a view from a pointer and a length is those two, and an empty view `NULL` and 0; a sub-view `[start, end)` the bytes from `start` to `end` clamped to the length, or empty; an element's or a byte's address, or `NULL` out of bounds; two views equal exactly when their lengths and bytes are, two empty views wherever they point (VERIFY-225); a prefix or suffix found exactly when it is no longer and its bytes are there; a C string's characters before its first NUL; a byte view of elements `sizeof(elem)` bytes each, for any length whose bytes `SIZE_MAX` counts; and a contract failing exactly where a precondition `slice.h` checks is broken (VERIFY-227) |
| `ownership.c` | `core/ownership.h`, eight functions: the five `DEFINE_OWNED` generates and the three `DEFINE_BORROWED` generates, at an element type `elem` | what `ownership.h` says each does, for a wrapper that holds `NULL` or any pointer into an object of 8 elements, one past its end included, and for `NULL` where a function takes a wrapper or a free function: a wrapper made from a pointer holds it; `owned_elem_unwrap` returns the held pointer and marks the wrapper consumed, holding `NULL`, and a second unwrap breaks its contract; `owned_elem_borrow` and `borrowed_elem_get` return it and leave the wrapper as it was; each `_is_valid` true exactly for a wrapper that holds a pointer that is not `NULL`; `owned_elem_drop` frees the held pointer once, with the function given, one of two that record their call, `NULL`s it, and leaves a wrapper that holds `NULL` alone, a second drop included; and a contract failing exactly where a precondition `ownership.h` checks is broken (VERIFY-228) |
| `vec.c` | `data/vec/vec.h`, the six functions at `int` whose goals `frama-c-vec` leaves unproved: `vec_int_fill`, `_insert`, `_remove`, `_append_array`, `_alloc` and `_free` | what `vec_impl.h` says each does, for a vector `NULL` or as its invariant allows, its buffer of up to 8 elements at any offset in an object of 8: `fill` appends the value up to the room left; `insert` puts the item at `i` and shifts the elements after it one further, `remove` gives the element at `i` and shifts those after it one back, `append_array` copies `count` elements past the length, each with its errors in their order, an error changing nothing; every other element, and the buffer and capacity, as they were; `alloc` an empty vector of `capacity` elements, its buffer its own heap object, or the empty vector, nothing left allocated; `free` frees what `alloc` gave and leaves the vector empty; and no contract failing under the preconditions (VERIFY-259) |
| `option.c` | `semantics/option/option.h`, the six combinators at `int` whose goals `frama-c-option` leaves unproved: `option_int_map`, `_and_then`, `_or_else`, `_filter`, `_combine_with` and `_eq` | what `option_defn.h` says each does, for any Option and a callback `NULL` or one of two that record their call, one of the two where the contract says the combinator calls it: `map` Some of `f`'s value for Some, None for None; `and_then` `f`'s Option for Some, None for None; `or_else` the Option for Some, `fallback`'s for None; `filter` the Option for Some whose value `pred` accepts, None otherwise; `combine_with` Some of `combine`'s value when both are Some, None otherwise; `eq` true for two Nones, false for a Some and a None, `eq`'s answer for two Somes; each callback called there, once, through the pointer given, with the values as they are, and nowhere else; with CBMC's checks of each call through a pointer (VERIFY-260) |
| `result.c` | `semantics/result/result.h`, the five combinators at `(int, VErr)` whose goals `frama-c-result` leaves unproved: `result_int_VErr_map`, `_map_err`, `_and_then`, `_or_else` and `_eq` | what `result_defn.h` says each does, for any Result and callbacks as in `option.c`: `map` Ok of `f`'s value for Ok, the Err unchanged; `map_err` Err of `f`'s error for Err, the Ok unchanged; `and_then` `f`'s Result for Ok, the Err unchanged; `or_else` `f`'s Result for Err, the Ok unchanged; `eq` false for an Ok and an Err, `eq_ok`'s answer for two Oks, `eq_err`'s for two Errs, the other never called; each callback called there, once, through the pointer given, with the values as they are, and nowhere else (VERIFY-260) |
| `bitset.c` | `data/bitset.h`, the ten functions whose goals `frama-c-bitset` leaves unproved: `bitset_init`, `_clear_padding`, `_set`, `_clear`, `_toggle`, `_clear_all`, `_set_all`, `_as_bytes`, `_as_cbytes` and `_as_borrowed_bytes`; and eight whose answer no contract states: `_count`, `_is_full`, `_find_first`, `_find_next`, `_find_last` and the three's `_option` forms | what `bitset.h` says each does, for `NULL`, a Bitset whose words are `NULL`, and any live one of 1 to 192 bits, its padding zero where the function requires it: `init` stores its words and capacity and zeroes `BITSET_WORD_COUNT` of the capacity words; `clear_padding` zeroes the bits from the capacity on and keeps those below; `set`, `clear` and `toggle` bit `i`, every other bit kept; `clear_all` every word zero; `set_all` every bit below the capacity set, the padding zero; `find_next` the least set bit above `prev` and below the capacity, or `BITSET_NPOS`, and `find_next_option` Some of it or None; `count` 0 where no bit is set and one more with one bit more, which is how many bits are set; `is_full` true exactly when each bit below the capacity is set; `find_first` the least set bit and `find_last` the greatest, or `BITSET_NPOS`, and the two `_option` forms Some of it or None; the views over the words, word count times 8 bytes, the borrowed one tagged with the Bitset; for `NULL` and `NULL` words nothing changed, the finds none and the views empty; no word past the word count written; and a contract failing exactly where a precondition it checks is broken (VERIFY-261; the six VERIFY-431) |
| `hashmap.c` | `data/hashmap/hashmap_impl.h`, the mask whose goal `frama-c-hashmap` leaves unproved: `hm_home` | a slot below the capacity, for any hash and any capacity of at least 1; and for a power of two, the only capacity `hashmap_init` accepts, the hash's remainder by it (VERIFY-262; until VERIFY-414 `hm_wrap` too, which compares now) |
| `hashmap_typed.c` | `data/hashmap/`'s three headers at `u64 -> int`, sixteen functions: `hashmap.h`'s thirteen, `hashmap_range.h`'s `hashmap_collect_keys` and `_collect_values`, and `hashmap_fmt.h`'s `hashmap_to_stringbuf` | what a map is for, on any sound map of 1, 2 or 4 slots, not an empty one alone: any keys, any values, any hash function, as many elements as the load limit allows, in any order that Robin Hood's rule allows. `insert` gives the key its value, `remove` takes it out and gives its value back, `get`, `get_or_null` and `contains_key` find a key exactly where a slot holds it; after each call every other key has what it had, and the map is sound again, so that what holds of one call holds of any number; `init` takes a power of two of slots in a buffer that holds them and is aligned for them, and nothing else; a walk meets each element once, in the slots' order, and so do the two collects and the text, up to where they find no room; and no contract fails. What a sound map is and what it holds the unit says by a look at every slot, not as `hashmap_get` finds a key (VERIFY-412) |
| `pq_order.c` | `data/priority_queue.h`, the nine functions that keep its order or give its front element: `pq_heapify`, `pq_push_result`, `pq_push`, `pq_pop_raw`, `pq_pop`, `pq_peek_raw`, `pq_peek`, `pq_remove_at_result` and `pq_remove_at` | what a priority queue is for, whatever the comparator, as long as its answers are those of an order, in which elements that differ may rank alike: on any queue of up to 7 elements whose heap is in order, not an empty one alone, in any capacity. No element comes before the one that `pop` and `peek` give; after each call the heap is in order again and the queue holds what it held, one element more or one less, each counted; so what holds of one call holds of any number. `heapify` puts elements in no order into one. A full queue refuses an element and an empty one gives none, and each stays as it was; and no contract fails (VERIFY-416) |
| `array.c` | `data/array.h` at `(int, 8)`, the three functions whose goals `frama-c-array` leaves unproved: `array_int_8_equal`, `_as_bytes` and `_as_cbytes`; and two whose answer no contract states: `_len` and `_size_bytes` | what `array.h` says each does, for any arrays: `equal` false for `NULL`, true for the same array, and otherwise true exactly when every element is equal; the two views over the elements, `N * sizeof(type)` bytes; a contract failing exactly where a view is given `NULL` (VERIFY-262); `len` `N`, and `size_bytes` `N * sizeof(type)` (VERIFY-431) |
| `borrow.c` | `semantics/borrow.h`, the two equalities whose goals `frama-c-borrow` leaves unproved: `borrowed_bytes_eq` and `borrowed_str_eq`; and `borrowed_str_slice`, whose contract says only whose its result is | for any two views of up to 8 bytes, `NULL` with length 0 or anywhere in two objects, the same, overlapping or apart: true exactly when they have the same length and the same bytes (VERIFY-262); a cut of a string is its characters from `start` to `end`, or to the last there is, empty where there is none, with the source of the one that it was cut from (VERIFY-431) |
| `vec_fmt.c` | `data/vec/vec_fmt.h` at `int`, the function whose goals `frama-c-vec-fmt` leaves unproved: `vec_int_to_stringbuf_cb` | what `vec_fmt.h` says it does, for `NULL` or any vector of up to 8 elements, a StringBuf `NULL` or not, and a callback `NULL` or one of two that record their calls: false for `NULL` and true for an empty vector, no call made; otherwise each element passed to the callback with the StringBuf, in order, once, through the pointer given, up to the first call that returns false and no later one; true exactly when every call returned true (VERIFY-262) |
| `priority_queue.c` | `data/priority_queue.h`, the function whose goal `frama-c-priority-queue` leaves unproved: `pq_cmp_` | the queue's comparator's answer, the comparator called once, through the queue's pointer, with the two elements and the queue's context, for a comparator any of two that record their call (VERIFY-262) |
| `vec_slice.c` | `data/vec/vec.h`, the view whose goal the `-CC` family `vec_slice` leaves unproved: `vec_int_as_bytes` | what `vec.h` says it does, for `NULL` or any vector of up to 8 elements: the elements' bytes, `len * sizeof(type)`, each read and its element's; empty for `NULL` and without a buffer (VERIFY-369) |
| `pq_typed.c` | `data/priority_queue.h`, the six typed functions at `int` whose goals the `-CC` family `pq` leaves unproved: `pq_int_push`, `_push_result`, `_pop`, `_pop_option`, `_peek` and `_peek_option` | what `priority_queue.h` says each does, for any ordered queue of up to 4 elements, by `algo_cmp_i32` or `algo_cmp_i32_desc`: a push adds the value, or refuses it at a full queue, left as it was; a pop removes the top and gives it, or drops it for `NULL`; a peek gives it and changes nothing; and after a push or a pop no element is before its parent, and each value is there as often as before, but for the one pushed or removed (VERIFY-369) |
| `algo.c` | `algo/`'s eight `*_impl.h` files, twenty-one functions | what each header says its function does, for any array of up to 5 elements, `NULL` where it has none, and any predicate, comparator and mapping: any, all, find and the searches answer as a plain scan does and leave the array as it was; filter, unique, map and reverse write the elements they should, in order, and no other; the sorts put the keys in order, equals as they came, each element once, `algo_sort` with 16 elements too, of two keys, through its buffer (VERIFY-370) |
| `algo_typed.c` | the nineteen functions that `algo/`'s macros make, `DEFINE_ALGO_ANY_ALL` to `DEFINE_ALGO_UNIQUE`, at `int`, fold's two among them | what each header says its function does, on slices of 0 to 4 of any ints, for any comparator, a predicate, a mapping and a fold's step: as `algo.c`'s, and a fold visits each element once, from the first, and stops at the first `Err`. `algo_sort` uses a buffer from 16 elements, so none is used here (VERIFY-374) |
| `dynvec.c` | `data/convenience/dynvec.h` at `int`, twenty-four functions | what `dynvec.h` says each does, for `NULL` or any vector of up to 3 elements: a call that succeeds leaves the elements that were there, in order, and the new ones where it says, the vector's own among them for `extend`; one that fails leaves the vector as it was, and fails only where there was no room; its buffer is a block of its own, of its capacity; after each call the vector is freed, nothing is left allocated, and no block is used or freed after it was freed. On the path `debug` its lifetime too: open until it is freed, with another ID exactly where the elements have moved (VERIFY-387) |
| `smallvec.c` | `data/convenience/smallvec.h` at `(int, 2)`, twenty-four functions | as `dynvec.c`'s, for a vector of up to 3 elements, inside it or spilled, to the heap or into an arena, one that is full among them: a spill goes where the vector was made to spill, once, and `free` gives a heap block back, and an arena's not (VERIFY-387) |
| `dynstring.c` | `data/convenience/dynstring.h`, twenty-three functions | as `dynvec.c`'s, for a string of up to 3 characters: the text that was there and the new one after it, with a `'\0'`, where the new one is another's or the string's own from any place on; `append_fmt` with a `vsnprintf` of the harness's, which reads its text as it writes, or fails (VERIFY-387) |
| `crc.c` | `util/crc.h`, thirty-one functions | the CRC catalogue's model of each, one bit of the message at a time, its parameters written there again: the CRC of a message of up to 2 bytes; an update over a byte from any CRC, and over the rest of a message cut in two; and each of the five loops over a byte from any register, by each polynomial the header gives it (VERIFY-389) |
| `file.c` | `util/file.h`, seven functions | what `file.h` says each does, on files of the harness's own, of up to 4 bytes, whose `fopen`, `fread`, `fwrite`, `fclose`, `ferror`, `rename` and `remove` may each fail: what is read, written, moved and removed, the error that is given, and each file opened closed, once (VERIFY-389) |
| `log.c` | `util/log/log.h`, five functions | a line is its level's prefix, the text, a newline and what the stream held, in that order, to `stdout` or `stderr` as the level says; whichever of the four steps fails, `Err`, and nothing after it (VERIFY-389) |
| `parse.c` | `util/parse.h`, seven functions | on texts of up to 4 characters, with a `strtoll`, `strtoull`, `strtod` and `strtof` of the harness's, which read any part of the text and give any value: which text they are given, in which base, `errno` 0 before them, and what is made of each answer (VERIFY-389) |
| `random.c` | `util/random.h`, eight functions | for any generator that `random_seed` can leave: PCG32's number and its next state, from the paper's definition; a bound's remainder for a draw that is kept, for any bound; and that a float drawn from a range lies in it (VERIFY-389) |
| `stopwatch.c` | `util/stopwatch.h`, seven functions | with a clock of the harness's, at any time: the time since the start in each unit, 0 for a stopwatch not started; and Windows' ticks in nanoseconds against the exact quotient, for rates of up to 16 a second (VERIFY-389) |
| `str_view.c` | `util/str/str_view.h`, five functions | what the header says of each, for views of up to 3 bytes, any, a zero among them (VERIFY-389) |
| `str.c` | `util/str/str.h`, thirteen functions | the same, for strings of up to 3 characters, each in a buffer that its terminator ends; `NULL` where the header takes it; and each allocation succeeding or not (VERIFY-389) |
| `str_split.c` | `util/str/str_split.h`, five functions | a split of a text of up to 4 characters against a list of its parts made there, a character at a time: how many, where each begins and ends, with room for all of them or fewer; and the trims, in place (VERIFY-389) |
| `str_join.c` | `util/str/str_join.h`, three functions | the join of up to 2 parts and a separator, each of up to 2 characters, against the text made there: every character, the terminator, nothing written past it, or the empty string where it does not fit (VERIFY-389) |
| `intern.c` | `util/str/intern.h`, eight functions | three texts of up to 2 bytes put one after another into a pool of up to 2 places, in an arena with any room: one view for equal texts, another for each other, its bytes and its terminator, and the errors where the pool or the arena is full; a pool that finds no room leaves the arena as it was (VERIFY-389); the slot of a text in a table with it, with room for it or without, and its copy in an arena with any room (VERIFY-406) |

Each harness, `harness_<function>`, takes its arguments as CBMC's
nondeterministic values and assumes its contract's `requires`; a bit or
byte position is nondeterministic too, so that the claim holds at each
one. Each unit's `control_false_claim` states something false, and must
fail. `cbmc.py` is the runner. Each harness of `bits.c` and `checked.c`
runs on two paths; `compare.h` and `ptr.h` have no builtin, and one path,
`portable`; `contract.c` runs on two, and `lifetime.c` on three:

| path | what |
|------|------|
| `builtins` | the header as GCC compiles it: GCC's builtins (`CANON_BITS_GNUC`, `CANON_HAS_BUILTIN_OVERFLOW`), which CBMC models |
| `fallback` | `-DCANON_BITS_FORCE_FALLBACK`, `-DCANON_CHECKED_FORCE_FALLBACK`: the portable code, which WP proves |
| `hosted`, `freestanding` | `contract.h` with the C library, and without it, `-DCANON_FREESTANDING` |
| `c11`, `gnu`, `plain` | `lifetime.h` under `-DCANON_LIFETIME_DEBUG`: C11's atomics, at CBMC's own C11; GCC's `__atomic` builtins, at C99 (`--c99`); and level 4's plain counter, `-DCANON_LIFETIME_NO_ATOMICS` |
| `hosted` (`memory.c`) | `memory.h` with the C library: a freestanding build leaves the heap's three out and changes no other function |
| `release`, `debug` | `arena.h` and `pool.h` as built, and with `-DCANON_ARENA_DEBUG -DCANON_LIFETIME_DEBUG`, the arena's counters, `arena_stats` and the lifetime tokens |
| `default`, `ndebug`, `strict`, `no_parent`, `debug` (`region.c`) | `region.h` as built; with `-DNDEBUG`, its `ensure_msg` checks off; with `-DNDEBUG -DCANON_STRICT`, on again; with `-DCANON_NO_REGION_PARENT`, `region_set_parent` left out; and with `-DCANON_ARENA_DEBUG -DCANON_LIFETIME_DEBUG` |
| `default`, `ndebug`, `odd` (`slice.c`) | `slice.h` as built, `DEFINE_SLICE` at `i32`; with `-DNDEBUG`, `slice_elem_get_unchecked`'s `ensure_msg` checks off; and with `-DSLICE_ELEM_ODD`, `DEFINE_SLICE` at a struct of three bytes |
| `default`, `no_require` (`ownership.c`) | `ownership.h` as built, `DEFINE_OWNED` and `DEFINE_BORROWED` at `i32`; and with `-DCANON_NO_REQUIRE`, its `require_msg` checks off, each harness giving only what the contracts ask |
| `default`, `no_require` (`vec.c`) | the vector as built, `DEFINE_VEC` at `int`; and with `-DCANON_NO_REQUIRE`, the build the proofs make, `mem_copy`'s check that its ranges do not overlap off |
| `default`, `no_require` (`array.c`) | the array as built; and with `-DCANON_NO_REQUIRE`, the build the proofs make, the views' check that they are not given `NULL` off |
| `default` (`hashmap.c`, `borrow.c`, `vec_fmt.c`, `priority_queue.c`, `vec_slice.c`, `pq_typed.c`, `algo.c`, `algo_typed.c`) | as built; the functions make no check that `CANON_NO_REQUIRE` or `NDEBUG` turns off |
| `default`, `no_require` (`bitset.c`) | the bitset as built; and with `-DCANON_NO_REQUIRE`, the build the proofs make, its checks of `init`'s arguments, an index and `clear_padding`'s `NULL` off |
| `default`, `no_require`, `debug` (`dynvec.c`, `smallvec.c`, `dynstring.c`) | the container as built; with `-DCANON_NO_REQUIRE`; and with `-DCANON_LIFETIME_DEBUG`, a lifetime in each |
| `default`, `no_require` (`util/`'s eleven) | the header as built; and with `-DCANON_NO_REQUIRE`, its contracts' checks off |
| `default` (`option.c`, `result.c`) | Option and Result as built, `CANON_OPTION(int)` and `CANON_RESULT(int, VErr)`; the combinators make no check that `CANON_NO_REQUIRE` or `NDEBUG` turns off, the properties CBMC counts the same with either |

CBMC's checks beside the harnesses' claims: `--bounds-check
--pointer-check --signed-overflow-check --undefined-shift-check
--div-by-zero-check`, every loop unwound 65 times, or as often as the unit says
(`unwind` in `cbmc.py`), and checked to need no more; for `ptr.c`, its pointer arithmetic too, `--pointer-overflow-check
--pointer-primitive-check`; for `lifetime.c`, `--nondet-static`, its
counter any value; for `memory.c`, `vec.c`, the three that grow, `str.c` and
`str_join.c`, `--malloc-may-fail --malloc-fail-null`,
`malloc` failing as it may and above CBMC's largest allocation, 2^55
bytes. Not `--conversion-check`, which also reports a
conversion to an unsigned type, which C defines (modulo), and so reports
`bits_bswap16`'s fallback, whose cast to `u16` of an `int` above 65535 its
contract states; nor `--unsigned-overflow-check`, unsigned arithmetic
wrapping by C's rule.

**Solvers.** CBMC solves with MiniSat 2.2.1, its own. Multiplication wider
than 16 bits is hard for a SAT solver: `harness_checked_mul_u32` did not
finish in ten minutes. The runs in `cbmc.py`'s `SOLVERS` solve with Z3,
Ubuntu's `z3` package, which decides each in seconds (VERIFY-215, the
author's choice); of `core/`'s, seven of them: `harness_checked_mul_u32` on both paths, and
`harness_checked_mul` and `harness_checked_mul_u64` on GCC's builtins;
`harness_ptr_elem` and `harness_ptr_elem_const`, an index times an
element size, which MiniSat did not decide in three minutes (VERIFY-217);
`harness_mem_alloc_array_checked`, a size times a count, which MiniSat did
not decide in five (VERIFY-219); and of `util/`'s, four of `random.c`'s and six
of `stopwatch.c`'s on each path, where a claim has the header's own
multiplication or division on its other side: one term to Z3, and two circuits
to MiniSat (VERIFY-389).
MiniSat is quick or slow on the same claims by the order of a formula's parts: a
change in a header that `hashmap_typed.c`'s `harness_hashmap_get` does not speak
of took it from 75 seconds to over ten minutes. What it has not decided in five
minutes is given to it again in another form, `--slice-formula`, without the
parts that no claim depends on (`hashmap_typed.c`'s have it from the start), and
then it has ten (VERIFY-436).
Six runs of `checked.c`, `UNDECIDED`, are not run: no solver tried, MiniSat, Z3
or CVC5, decides them in minutes (VERIFY-215 says which and how long), and WP
and the tests hold them: the 64-bit fallback's overflow check by
division, `harness_checked_mul` and `harness_checked_mul_u64`, and
`harness_checked_mul_isize` and `harness_checked_mul_i64` on both paths
(VERIFY-399).

**A false report, set aside.** CBMC 5.95.1 reports every negative
difference of two pointers as a signed overflow: its test of an overflow
of `p - q`, for two pointers into one object, is exactly `p < q`, while
the difference it computes is right; VERIFY-217 measured both, with CBMC.
`ptr_diff` returns negative differences by its contract, so its harness's
property `ptr_diff.overflow.1` fails. `cbmc.py`'s `SET_ASIDE` sets it
aside strictly, as the author chose: the harness is verified when exactly
that property fails and every other holds, and should it hold, on a CBMC
that no longer reports it, the run fails until the entry goes. CBMC
decides each property apart, a failed one not assumed after it, so the
harness's own claim, the offsets' difference, holds for every pair.

**A function a path leaves out.** A header's `#if` can leave a function
out: `contract_default_handler` in a freestanding build,
`canon_lifetime_inc64_cas_`, MSVC's compare-and-swap loop at x86, behind
`#include <intrin.h>`, on every path a GCC build reaches, and `arena_stats`
in a release build. `cbmc.py`'s `ABSENT` names each, with its record
(VERIFY-218, VERIFY-220): `run` checks that the
path's source, as CBMC preprocesses it, has no such name, and does not run
its harness there, and a function every path leaves out has no harness,
as the author chose for MSVC's loop. The Win32 job's `lifetime_test` runs
that loop.

**Stubs.** `contract.c` defines the C library's `abort()` and GCC's
`__builtin_trap()`: each checks that the handler was called as many times
as the harness expects, then ends the path, as CBMC's own `abort()` does.
CBMC 5.95.1 lets a run go on past `__builtin_trap()`, where GCC's trap
stops the program (VERIFY-218 measured).

A harness passes when CBMC says "VERIFICATION SUCCESSFUL" within 600
seconds. Each control must fail on each path, by its one property: a run
in which CBMC finds nothing wrong there means nothing. Every function of a
header must have its harness, but one no path defines, and every harness
a function: a function added to a header of `core/primitives/`, to
`core/memory.h`, `core/arena.h`, `core/pool.h`, `core/region.h`,
`core/slice.h` or `core/ownership.h` needs one here, a macro's at the
instance its unit defines (`slice.c`'s and `ownership.c`'s `elem`).
`vec.c` is the other kind: its unit names its functions, and `check`
holds them to the goals `frama-c-vec` pins, read as `8 · Records` reads
them: each function names a pinned goal, and each pinned goal of
`vec_int_`'s functions is a named function's. A goal WP proves at last,
or one it leaves of another function, changes the six (VERIFY-259).
`option.c` and `result.c` are of that kind too, held to `frama-c-option`'s
and `frama-c-result`'s pins. A goal is the function's whose name is the
longest of the instance's to begin it, the names read from the header's
file of names, `vec_mangle.h`, `option_mangle.h` or `result_mangle.h`, at
the unit's instance: `result_int_VErr_map_err`'s goal is `map_err`'s, not
`map`'s, and a goal of `vec_int_remove_option` is not `vec_int_remove`'s
(VERIFY-260). `bitset.c` too, held to `frama-c-bitset`'s pins, its names
the header's own functions, the bitset having no file of names: a goal of
`bitset_set_all` is not `bitset_set`'s (VERIFY-261). `hashmap.c`,
`array.c`, `borrow.c`, `vec_fmt.c` and `priority_queue.c` too: `array.c`'s
names its header's at `(int, 8)`, `vec_fmt.c`'s `vec_fmt.h`'s own file of
names at `int`, and a name that ends in `_`, as `pq_cmp_`, begins its
goals without another, as WP writes them; a function defined with
ownership.h's `borrowed(T)` for its return type, as array.h's views are,
is read by the name after it (VERIFY-262). `vec_slice.c` and `pq_typed.c`
too, held to the pins of the `-CC` families `vec_slice` and `pq`
(VERIFY-369).

**What CBMC 5.95.1 misjudged, and how `vec.c` gives it what it decides
correctly** (VERIFY-259 measured): after a `memmove` or `memcpy` of a size
it keeps symbolic into an object it types as `int`s, one allocated as
`n * sizeof(int)`, it leaves the elements written as they were, and finds
a true claim false; so the objects here are allocated by their size in
bytes, which it types as bytes. And it found `remove`'s shift false where
the vector's address was `malloc`'s, or `NULL` on another path; so the
vector is a static object, given to a call, or `NULL` in its place, in
calls of their own. Both are MiniSat's verdicts through CBMC's
bit-blasting: with `--z3` or `--cvc5`, `remove` with the vector's address
`malloc`'s is verified, and the objects typed as `int`s end in errors,
undecided; and CBMC stops building the trace of `remove`'s false failure,
an invariant failing in `flattening/boolbv_get.cpp`. Eighteen faults
planted in a copy of `vec_impl.h`, one at a time, each refuted on both
paths, show the harnesses still see what each claims. `bitset.c`'s words
are allocated by their size in bytes for the same reason: a `memset` of a
size CBMC keeps symbolic, `mem_zero`'s and `mem_set`'s, into an object it
types as `u64`s leaves a word it writes as it was, and `init`'s, `clear_all`'s
and `set_all`'s claims are found false; with `--z3` or `--cvc5`, errors,
undecided (VERIFY-261 measured).

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/checked.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/compare.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ptr.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/contract.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/lifetime.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/memory.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/arena.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/pool.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/region.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/slice.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ownership.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/vec.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/option.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/result.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/bitset.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/hashmap.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/array.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/borrow.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/vec_fmt.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/priority_queue.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/vec_slice.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/pq_typed.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/algo.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/algo_typed.c
    python3 tools/cbmc/cbmc.py check

`run` writes each harness's output to `cbmc_out/`, run from the
repository's root; locally, on Ubuntu 24.04: `cbmc`, which preprocesses
with the system's `gcc`, and `z3`. `check` is `8 · Records'`: the
functions and the harnesses one for one, the functions of the units
of '87, `vec.c` to `priority_queue.c`, `vec_slice.c` and `pq_typed.c`, and the goals their proof jobs pin, each
undecided run named in its record, each
property set aside named in its, and each function a path leaves out
named in its.

**Trusted**: CBMC 5.95.1 (Ubuntu 24.04's package), its SAT solver,
MiniSat 2.2.1, and its models of GCC's builtins, of a pointer, an object
and an offset in it, of a call through a pointer to a function, a choice
among the functions of its type the program takes the address of, of the
C library's `fprintf` and `fflush`, `malloc`
and `free`, and `memcpy`, `memmove`, `memset` and `memcmp`, and of C11's
and GCC's atomic operations, with one thread; the stubs of `abort()` and
`__builtin_trap()` here; Z3 4.8.12 (Ubuntu's) for the runs it solves;
the preprocessor, `gcc -E`. CBMC shares no code with Frama-C, Why3 or the
provers; Z3 is also one of WP's provers, there 4.15.2, pinned by the
Frama-C setup.

**A second model checker.** `19 · CPAchecker` gives harnesses of this
directory, unchanged, to CPAchecker, which reaches its verdicts by other
methods; its units are in `tools/cpachecker/README.md` (VERIFY-229 to
VERIFY-231). A harness of one of them changed here changes what it checks
there, and starts both workflows.

**Runs.** From each record's run 1, enforced: measured before it with the
same packages. The predictions and their scores are in
`docs/deviations.md`.
