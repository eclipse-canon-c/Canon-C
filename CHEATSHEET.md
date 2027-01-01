# Canon-C Cheatsheet

> Quick reference for translating raw C constructs into their safe,
> verification-ready Canon-C forms.

Two ways in: by [what you need](#what-do-you-need), or by
[the C you have](#table-of-c-constructs).

---

<a name="what-do-you-need"></a>
## What do you need?

By what you want to have, whatever C you have now. The last column is where
this cheatsheet shows it; a header not shown says how it is used itself.
Every public header of the library is here.

### Values and errors

| You need | Use | Header | Shown in |
|---|---|---|---|
| a value that may be missing | Option: `CANON_OPTION(T)` | `semantics/option/option.h` | [`return`](#c-return), case 1 |
| a value, or the error that took its place | Result: `CANON_RESULT(T, Error)` | `semantics/result/result.h` | [`return`](#c-return), case 2 |
| errors with a number and a text | `Error`, `error_message` | `semantics/error.h` | [`setjmp`](#c-setjmp) |
| an error that says where it came from | `Diag`, `DIAG_PUSH` | `semantics/diag.h` | [`return`](#c-return), case 3 |
| arithmetic that tells you when it overflows | `checked_add`, `checked_mul`, … | `core/primitives/checked.h` | [Arithmetic](#c-arith), case 1 |
| arithmetic that stops at the type's limit | `saturating_add_u8`, … | `core/primitives/saturating.h` | [Arithmetic](#c-arith), case 4 |
| types of a fixed width, and their limits | `u8` … `i64`, `usize`, `CANON_U32_MAX`, … | `core/primitives/types.h` | [Integer types](#c-widths) |
| a size in KB or MB, an alignment | `CANON_KB`, `CANON_DEFAULT_ALIGN` | `core/primitives/sizes.h` | [`#define`](#c-define), case 5 |
| the smaller, the larger, the order of two values | `algo_cmp_i32`, … | `core/primitives/compare.h` | [Comparison](#c-compare), case 1 |
| bits set, tested, counted, rotated | `bits_set`, `bits_popcount`, … | `core/primitives/bits.h` | [Bitwise](#c-bitwise), case 1 |

### Memory

| You need | Use | Header | Shown in |
|---|---|---|---|
| memory taken piece by piece, given back all at once | `Arena` | `core/arena.h` | [`malloc`](#c-heap), case 2 |
| many objects of one size | `Pool` | `core/pool.h` | [`malloc`](#c-heap), case 4 |
| the heap, its sizes multiplied safely | `mem_alloc_array`, `mem_free` | `core/memory.h` | [`malloc`](#c-heap), case 1 |
| memory copied, cleared, compared | `mem_copy`, `mem_zero`, `mem_equal` | `core/memory.h` | [`memcpy`](#c-mem), case 1 |
| a cleanup at the end of a block | `DEFER` | `core/scope.h` | [`goto`](#c-goto), case 1 |
| several cleanups, decided as the work goes | `Region` | `core/region.h` | [`goto`](#c-goto), case 3 |
| a pointer that says who frees it | `owned`, `borrowed` | `core/ownership.h` | [`struct`](#c-struct), case 2 |
| a view that must not outlive its source | `borrowed_str`, `borrowed_bytes` | `semantics/borrow.h` | [Address-of](#c-addrderef), case 3 |
| to have such views checked as the program runs | CMake's `-DCANON_LIFETIME=debug` | `core/primitives/lifetime.h` | [Address-of](#c-addrderef), case 3 |
| a pointer tested, or aligned | `ptr_align_up`, … | `core/primitives/ptr.h` | [Pointer](#c-ptr), case 3 |

### Collections

None takes memory of its own but the two that say so.

| You need | Use | Header | Shown in |
|---|---|---|---|
| a pointer and its length as one value | slice: `DEFINE_SLICE(T)`, `bytes_t`, `str_t` | `core/slice.h` | [Array](#c-array), case 1 |
| an array whose length is in its type | `DEFINE_ARRAY(T, N)` | `data/array.h` | [Array](#c-array), case 2 |
| a list, up to a size you give | `DEFINE_VEC` | `data/vec/vec.h` | [Array](#c-array), case 4 |
| a list that grows on the heap | `DEFINE_DYNVEC(T)` | `data/convenience/dynvec.h` | [`malloc`](#c-heap), case 3 |
| a short list that takes the heap only when it grows long | `DEFINE_SMALLVEC(T, N)` | `data/convenience/smallvec.h` | its header |
| first in, first out | `DEFINE_QUEUE` | `data/queue.h` | [Array](#c-array), case 5 |
| in and out at both ends | `DEFINE_DEQUE` | `data/deque/deque.h` | [Array](#c-array), case 5 |
| last in, first out | `DEFINE_STACK` | `data/stack.h` | [Array](#c-array), case 6 |
| the smallest, or the most urgent, first | `DEFINE_PRIORITY_QUEUE(T)` | `data/priority_queue.h` | [Array](#c-array), case 7 |
| a value looked up by a key | `hashmap` | `data/hashmap/hashmap.h` | [Array](#c-array), case 8 |
| a set of flags | `Bitset` | `data/bitset.h` | [Bitwise](#c-bitwise), case 5 |
| a run of numbers: from, to, by steps | `range`, `RANGE_FOR` | `data/range.h` | [`for`](#c-for), case 8 |
| a list filled from such a run | `vec_T_extend_from_range` | `data/vec/vec_range.h` | its header |
| a map's keys or values as a list | `hashmap_collect_keys`, `HASHMAP_FOR_EACH` | `data/hashmap/hashmap_range.h` | its header |
| a list or a map written out as text | `vec_T_to_stringbuf`, `hashmap_to_stringbuf` | `data/vec/vec_fmt.h`, `data/hashmap/hashmap_fmt.h` | their headers |

### Work on every element

| You need | Use | Header | Shown in |
|---|---|---|---|
| the first element that passes a test | `algo_find` | `algo/find/find.h` | [`for`](#c-for), case 3 |
| each element changed | `algo_map` | `algo/map/map.h` | [`for`](#c-for), case 4 |
| the elements that pass a test | `algo_filter` | `algo/filter/filter.h` | [`for`](#c-for), case 5 |
| one value made of all of them | `ALGO_FOLD` | `algo/fold/fold.h` | [`for`](#c-for), case 6 |
| whether one passes a test, or all do | `algo_any`, `algo_all` | `algo/any_all/any_all.h` | [`for`](#c-for), case 6 |
| the order turned round | `algo_reverse` | `algo/reverse/reverse.h` | [`for`](#c-for), case 7 |
| repeats dropped | `algo_unique` | `algo/unique/unique.h` | [`for`](#c-for), case 7 |
| the elements sorted | `algo_sort` | `algo/sort/sort.h` | [Function pointers](#c-fn-ptr), case 3 |
| an element found in a sorted array | `algo_binary_search`, `algo_lower_bound` | `algo/search/search.h` | [Function pointers](#c-fn-ptr), case 4 |

### Text, files and the rest

| You need | Use | Header | Shown in |
|---|---|---|---|
| a C string copied, joined to another, compared | `cstr_copy_into`, `cstr_equal`, … | `util/str/str.h` | [String functions](#c-str), case 1 |
| a text with its length: searched, trimmed | `str_find_char`, `str_trim_whitespace`, … | `util/str/str_view.h` | its header |
| a text cut at a separator | `str_split` | `util/str/str_split.h` | [String functions](#c-str), case 4 |
| texts joined with one | `cstr_join`, `str_join` | `util/str/str_join.h` | [String functions](#c-str), case 6 |
| a text built piece by piece, in a buffer of yours | `StringBuf` | `data/stringbuf.h` | [String functions](#c-str), case 5 |
| the same, growing on the heap | `DynString` | `data/convenience/dynstring.h` | [String functions](#c-str), case 5 |
| names compared as fast as pointers | `InternPool` | `util/str/intern.h` | [String functions](#c-str), case 7 |
| a number read from a text | `parse_i64`, `parse_u64`, `parse_f64`, `parse_f32` | `util/parse.h` | [String functions](#c-str), case 3 |
| a whole file read or written | `file_read_all_arena`, `file_write_all` | `util/file.h` | [Files](#c-file), case 1 |
| a line in a log | `LOG_INFO`, `LOG_ERROR_FMT`, … | `util/log/log_macros.h` | [Variadic functions](#c-variadic), case 3 |
| the same, with whether it was written | `log_msg`, `log_fmt` | `util/log/log.h` | [Variadic functions](#c-variadic), case 3 |
| how long something took | `Stopwatch` | `util/stopwatch.h` | [Arithmetic](#c-arith), case 5 |
| random numbers you can repeat | `Random`, `random_range` | `util/random.h` | [Arithmetic](#c-arith), case 6 |
| the bits of a word in reverse order | `bits_test` and `bits_set`, in a loop | `core/primitives/bits.h` | [Bitwise](#c-bitwise), case 6 |
| a number in as few bytes as it needs (a varint) | `bits_insert` and `bits_test`, in a loop | `core/primitives/bits.h` | [Bitwise](#c-bitwise), case 7 |
| a checksum | `crc32_iso_hdlc`, … | `util/crc.h` | [Bitwise](#c-bitwise), case 4 |

### Checks

| You need | Use | Header | Shown in |
|---|---|---|---|
| a condition your callers must meet | `require`, `require_msg` | `core/primitives/contract.h` | [`assert`](#c-assert), case 1 |
| a check on your own logic | `ensure`, `ensure_msg` | `core/primitives/contract.h` | [`assert`](#c-assert), case 2 |

With an RTOS or in a car: `docs/threadx/README.md` (Eclipse ThreadX) and
`docs/autosar-classic.md` (AUTOSAR Classic).

---

## Table of C constructs

### Declarations
- [`Variable definition`](#c-var)
- [`Pointer definition`](#c-ptr)
- [`Array`](#c-array)
- [`String literal` / `char[]`](#c-strlit)
- [`Integer types & widths`](#c-widths)
- [`Floating-point types`](#c-float)
- [`typedef`](#c-typedef)
- [`const` / `volatile` qualifiers](#c-qualifiers)
- [`restrict` qualifier](#c-restrict)
- [`Storage classes (static, extern, register, auto)`](#c-storage)
- [`Designated & compound initializers`](#c-init)

### Aggregates
- [`struct`](#c-struct)
- [`union`](#c-union)
- [`enum`](#c-enum)
- [`Bitfields`](#c-bitfield)
- [`Flexible array member`](#c-flexarray)

### Operators
- [`Arithmetic (+ - * / %)`](#c-arith)
- [`Increment / decrement (++ --)`](#c-incdec)
- [`Assignment & compound assignment (= += ...)`](#c-assign)
- [`Bitwise (<< >> & | ^ ~)`](#c-bitwise)
- [`Comparison (< > <= >= == !=)`](#c-compare)
- [`Logical (&& || !)`](#c-logical)
- [`Ternary (?:)`](#c-ternary)
- [`sizeof` / `_Alignof`](#c-sizeof)
- [`Cast`](#c-cast)
- [`Address-of & dereference (& *)`](#c-addrderef)
- [`Member access (. ->)`](#c-member)
- [`Subscript ([])`](#c-subscript)

### Control flow
- [`if` / `else`](#c-if)
- [`switch` / `case` / `default`](#c-switch)
- [`for`](#c-for)
- [`while`](#c-while)
- [`do` / `while`](#c-do)
- [`break` / `continue`](#c-breakcont)
- [`goto` / labels](#c-goto)
- [`setjmp` / `longjmp`](#c-setjmp)
- [`return`](#c-return)

### Functions
- [`Function definition`](#c-fn-def)
- [`Function parameters`](#c-fn-params)
- [`Return value`](#c-fn-return)
- [`Function pointers`](#c-fn-ptr)
- [`Variadic functions`](#c-variadic)

### Memory
- [`malloc` / `calloc` / `realloc` / `free`](#c-heap)
- [`memcpy` / `memmove` / `memset` / `memcmp`](#c-mem)
- [`String functions (strcpy, strlen, ...)`](#c-str)

### Files
- [`Files (fopen, fread, fwrite, ...)`](#c-file)

### Preprocessor
- [`#define` macros](#c-define)
- [`#include`](#c-include)
- [`Conditional compilation (#if / #ifdef)`](#c-ifdef)

### Diagnostics
- [`assert`](#c-assert)
- [`Compile-time assertion`](#c-staticassert)

---

## How to use this cheatsheet

This document is organized around the question a porter actually asks: *"I have
this piece of raw C — what is its safe Canon-C form?"* You read it
construct-first.

**Or start from what you need.** [What do you need?](#what-do-you-need) goes
the other way: from "a value that may be missing" or "a queue" to the header
and to the entry that shows it. It names every public header of the library.

**Start from the Table of C constructs.** Find the construct your code uses —
a `for` loop, a `malloc`, a pointer dereference, a `switch`. Each entry gives
you, side by side, the raw C form you likely wrote and the Canon-C form that
replaces it, plus a one-line note on what the safe form buys you and what it
still leaves to you.

**Two kinds of replacement.** Some constructs translate to a *code shape* with
no function behind it — an initialized-at-declaration variable, a `require_msg`
precondition instead of a hand-rolled NULL branch, a single `goto cleanup;`
label. Those are written out in full, right here, ready to copy. Other constructs
translate to a *real Canon-C function* — overflow-safe arithmetic, bounds-checked
access, allocation — in which case the entry names the header that owns it
(`checked.h`, `slice.h`, `arena.h`, …) so you can open that header for the exact
signature, full example, and verification status.

**One `.c` file of your program defines `CANON_CONTRACT_IMPL`** before it
includes Canon-C: that file holds the contract handler, which the others
refer to. With none, or with two, the program does not link (the README,
"Usage").

**Some hazards live inside another construct's entry.** Not every C hazard gets
its own row. A `void*` cast-and-dereference, for instance, is covered under
[`Pointer definition`](#c-ptr) (NULL and alignment) and [`Cast`](#c-cast)
(casting back to a concrete type), because that is where a porter meets it. When
a row would only repeat another, it points there instead of duplicating it.

**Each entry lists the minimal include set.** An entry names only the
header(s) you actually need to `#include` for that construct — relying on
Canon-C's own transitive includes rather than listing the full chain. If
`ptr.h` already pulls in `types.h`, the entry shows `ptr.h` alone. A case that
needs a header more has its `#include` in its own block.

**A note on include paths.** Headers live at the layer they belong to, so the
paths differ by design: core primitives are under `core/primitives/`
(`types.h`, `contract.h`, `checked.h`, …), while higher core modules are under
`core/` directly (`slice.h`, `scope.h`, `arena.h`, `memory.h`). The paths shown
in each entry are real, not typos — copy them as written.

**A word on what "safe" means here.** Copying a form from this cheatsheet makes
your code *verification-ready* — shaped so a verifier can reason about it and so
common undefined behavior is guarded — not automatically *verified*. Only the
Canon-C substrate headers themselves are formally proved, in CI; your code is
proved when you run the verifier over it. The forms here are written to be the
shape that does not fight the prover and does not strand a coverage outcome, so
that when you do verify, these constructs are not what blocks you.

**These are sequential safe forms — concurrency is yours to manage.** Every form
in this cheatsheet is safe under *single-threaded access to a given object*. That
is the precondition Canon-C's proofs assume, and it is a deliberate scope choice:
the library provides no locks and makes no thread-safety guarantee. A Canon-C
object — an arena, a flags word, a slice, a pool — shared across two preempting
threads or touched from an ISR is outside the verified envelope, and the safety
the form buys you no longer holds. When pairing Canon-C with an RTOS (ThreadX or
otherwise), the discipline is: **thread-confine each object to one task, or guard
every access with a kernel mutex**, and pass data between tasks through the
kernel's own queues rather than a shared Canon-C container. Pure, stateless
functions — everything in `checked.h`, `saturating.h`, `bits.h`, `compare.h`, and `crc.h`, which read
only their arguments and write only through caller-provided out-parameters —
are safe to call from any thread: the hazard is shared mutable *objects*, not
calls. One ISR-specific trap: the default contract handler prints via
`fprintf`, so a contract firing in interrupt context before the handler has
been retargeted is a hard fault with no diagnostics. On bare-metal or RTOS
targets, install your replacement handler at startup — before any Canon-C
call can occur in ISR context (the custom-handler hook is the same one the
[`assert`](#c-assert) entry describes).

**Not everything has a Canon-C form.** A few constructs in the table —
variadics, `union`, bit-fields, flexible array members, `volatile`,
`restrict`, `setjmp`/`longjmp`, most of the preprocessor — exist in C but
have no safe Canon-C replacement by design; their entries say so plainly,
and give the plain C's rule, rather than inventing one. When that happens, the honest move is the
documented workaround, not a forced wrapper.

**The headers are the authority.** This cheatsheet orients you and gets you
moving; for the exact signature, the full ACSL contract, and the precise
verification status of any function it names, open that header and read the
source. Where the two ever disagree, the header is correct and this document is
stale.

**What CI checks here.** Every SAFE block compiles as shown: `17 · README
examples` builds each one in a scaffold of `tools/cheatsheet/`, which
declares the names the block leaves to its program and gives no header of
Canon-C's, so that the headers the entry names are the ones the block
needs; GCC and Clang build it at `-O0` and `-O2`, with the project's
warnings as errors, those of unused names aside (VERIFY-318). Each link
of the table reaches an entry, and each entry is in the table. "What do
you need?" names every public header, each at its path, with names the
header has, and each case it sends you to is there. A RAW
block is not built: it is the C you have. That a form compiles is what
is checked, not that it is proved.

---

<a name="c-var"></a>
## `Variable definition`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `types.h` (the aliases and their range constants), `contract.h`
> (`require_msg`), so:
> ```c
> #include "core/primitives/types.h"
> #include "core/primitives/contract.h"
> ```

A raw C variable definition has three independent failure modes. Find the one
your code matches.

<details>
<summary><b>1 — Read before assignment</b></summary>

```c
/* RAW — indeterminate value if a path reaches the use without assigning */
usize count;
/* ... */
return count;
```
```c
/* SAFE — define and initialize in one step */
usize count = 0;
return count;
```
> Buys you: no indeterminate-value read. A verifier rejects a read of a
> possibly-uninitialized variable outright, so this is what lets the proof
> proceed past the definition. Costs nothing at runtime.

</details>

<details>
<summary><b>2 — Platform-width type where the width matters</b></summary>

```c
/* RAW — width and signedness left to the platform; intent unclear */
unsigned long flags = 0;
int           index = 0;
long          offset = 0;
```
```c
/* SAFE — explicit-width aliases (types.h); width is part of the name */
u32   flags  = 0;   /* exactly 32 bits, unsigned                       */
usize index  = 0;   /* unsigned, pointer-width — for sizes and indices */
isize offset = 0;   /* signed, pointer-width — for differences/offsets */
```
> Buys you: overflow and truncation reasoning is local to the use site,
> because the width is visible in the type name. Full set in `types.h`:
> `u8 u16 u32 u64`, `i8 i16 i32 i64`, `usize`, `isize`, `f32`, `f64`.

</details>

<details>
<summary><b>3 — Value that may not fit the type</b></summary>

```c
/* RAW — a value past the type's max is silently truncated on assignment.
   i8 holds -128..127; 129 does not fit. */
i8 level = (i8)v;      /* if v == 129, level becomes -127 — no warning */
```
```c
/* SAFE — range-check against the type's named limit before narrowing */
require_msg(v >= CANON_I8_MIN && v <= CANON_I8_MAX, "level out of i8 range");
i8 level = (i8)v;      /* provably in range past this point */
```
> Buys you: an out-of-range narrowing is caught at the boundary instead of
> silently wrapping. Of an unsigned `v`, test the upper limit alone: compared
> with a `u32` or a `u64`, `CANON_I8_MIN` becomes a large number, and the lower
> test refuses every value. Use `require_msg`, **not** `ensure_msg` — this guards an
> input and must survive release builds; `ensure_msg` is compiled out under
> `NDEBUG` unless `CANON_STRICT` is set. `require_msg` is itself compiled out
> only under `-DCANON_NO_REQUIRE`, once the range is formally proved, so the
> check is free in a verified build. Range constants per type are in `types.h`
> (`CANON_I8_MIN/MAX` … `CANON_I64_MIN/MAX`, `CANON_U8_MAX` … `CANON_U64_MAX`,
> `CANON_USIZE_MAX`, `CANON_ISIZE_MIN/MAX`).
>
> If `level` only ever holds small constants, the real fix is simpler: pick a
> type wide enough that the value always fits, and case 3 disappears.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-ptr"></a>
## `Pointer definition`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `ptr.h` (`ptr_is_aligned`, `ptr_is_valid`, `ptr_or`, `ALIGN_OF`).
> `ptr.h` pulls in `types.h` and `contract.h` (for `require_msg`), so:
> ```c
> #include "core/primitives/ptr.h"
> ```

A raw pointer definition has three failure modes. The first two are about the
pointer *value*; the third is about whether you may dereference it as the type
you cast to.

<details>
<summary><b>1 — Uninitialized pointer</b></summary>

```c
/* RAW — indeterminate; a stray dereference reads or writes a garbage address */
Config* cfg;
/* ... */
use(cfg);
```
```c
/* SAFE — initialize to NULL at definition; a NULL deref faults loudly
   instead of corrupting a random address silently */
Config* cfg = NULL;
```
> Buys you: a defined initial value. An uninitialized pointer dereference is
> undefined behavior with no diagnostic; a NULL one is a deterministic fault.
> This is the value half of the problem — see case 2 for the deref guard.

</details>

<details>
<summary><b>2 — Dereference without a NULL guard</b></summary>

```c
/* RAW — undefined behavior if p is NULL */
void f(Config* p) {
    use(p->field);
}
```
```c
/* SAFE — guard as a precondition before any dereference */
void f(Config* p) {
    require_msg(ptr_is_valid(p), "f: p is NULL");
    use(p->field);
}
```
> Buys you: the NULL case is caught at the boundary. `ptr_is_valid(p)` (ptr.h)
> is just an explicit `p != NULL` — the header recommends it inside contract
> macros so the intent reads unambiguously; plain `p != NULL` is equally fine.
>
> Use `require_msg`, **not** `ensure_msg` — this guards an input and must
> survive release; `ensure_msg` is compiled out under `NDEBUG` unless
> `CANON_STRICT`. `require_msg` is compiled out only under `-DCANON_NO_REQUIRE`,
> once the precondition is formally proved, so it is free in a verified build.
>
> **Which guard you need depends on NULL's meaning** (ptr.h's discipline):
> if NULL is a *bug* (a required pointer is missing), guard with `require_msg`.
> If NULL is a *valid input* with a sensible default, don't guard — fold it
> with `ptr_or(p, fallback)` instead, which returns `fallback` when `p` is NULL.

</details>

<details>
<summary><b>3 — Casting to a type the address may not be aligned for</b></summary>

```c
/* RAW — a NULL guard does NOT cover this. Dereferencing an int* whose
   address isn't int-aligned is undefined behavior on its own. */
void f(void* p) {
    require_msg(ptr_is_valid(p), "f: p is NULL");
    int* ip = (int*)p;
    use(*ip);                /* UB if p is not int-aligned */
}
```
```c
/* SAFE — guard alignment as well as null before the typed dereference */
void f(void* p) {
    require_msg(ptr_is_valid(p), "f: p is NULL");
    require_msg(ptr_is_aligned(p, ALIGN_OF(int)),
               "f: p is not int-aligned");
    int* ip = (int*)p;
    use(*ip);                /* now safe to dereference as int */
}
```
> Buys you: the second, easily-missed UB of a typed-pointer definition. A
> `void*` (or any under-aligned pointer) cast to `int*` and dereferenced is
> undefined behavior independent of whether it's NULL — the NULL guard alone
> leaves it open. `ptr_is_aligned(p, align)` (ptr.h, null-tolerant: returns
> `false` on NULL) tests it; `ALIGN_OF(type)` (ptr.h) gives the required
> alignment at compile time.
>
> This only applies when you *cast and dereference* as a wider type — a
> `char*`/`u8*` view needs only the NULL guard, since byte access has no
> alignment requirement.
>
> Note: `ALIGN_OF` is C11's `_Alignof`, and at C99 the compiler's own operator
> (GCC, Clang, MSVC). Only with `CANON_NO_GNU_EXTENSIONS` at C99 is it an
> `offsetof` of a type defined inside it, which Clang's `-Wpedantic` reports
> (`-Wgnu-offsetof-extensions`) — harmless, but expected.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-array"></a>
## `Array`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `array.h` (`DEFINE_ARRAY`), which pulls in `slice.h`
> (`DEFINE_SLICE`) and `option.h` (`CANON_OPTION`); `arena.h` for case 3.
> So:
> ```c
> #include "data/array.h"
> #include "core/arena.h"
> ```

A raw C array has three failure modes of its own. An index past its end is
the fourth, and [`Subscript`](#c-subscript)'s. Cases 4 to 8 are what C programs
build on an array by hand: a list, a queue, a stack, a sorted array, a table.

<details>
<summary><b>1 — The length lost at a function call</b></summary>

```c
/* RAW — an array parameter is a pointer: sizeof gives the pointer's size,
   and the 16 in the brackets is neither checked nor kept */
usize count_zeros(i32 values[16]) {
    usize n = 0;
    for (usize i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        if (values[i] == 0) { n++; }   /* 2 iterations on x86-64, not 16 */
    }
    return n;
}
```
```c
/* SAFE — pass a slice: the length travels with the pointer */
DEFINE_SLICE(i32)                      /* once, at file scope */

usize count_zeros(slice_i32 values) {
    usize n = 0;
    for (usize i = 0; i < values.len; i++) {
        if (values.ptr[i] == 0) { n++; }
    }
    return n;
}
```
> Buys you: the callee reads `values.len`, which the caller sets where the
> array's size is known: `count_zeros(slice_i32_from(data, sizeof data /
> sizeof data[0]))`. `slice_i32_from` refuses a `NULL` pointer with a
> non-zero length. GCC and Clang warn about `sizeof` on an array parameter
> (`-Wsizeof-array-argument`), but a parameter's length is never checked.
>
> Canon-C has no macro for an array's element count, and needs none:
> `sizeof data / sizeof data[0]` is the form, where `data` is the array
> itself, never a parameter.

</details>

<details>
<summary><b>2 — An element read before it is written</b></summary>

```c
/* RAW — the 8 is repeated wherever the length is needed, and an element
   never written reads as garbage */
i32 gains[8];
gains[3] = 42;
i32 g = gains[5];                      /* indeterminate */
```
```c
/* SAFE — the length is in the type, and every element starts at zero */
CANON_OPTION(i32)                      /* once, at file scope: array.h names option_i32 */
DEFINE_SLICE(i32)                      /* once: and slice_i32 */
DEFINE_ARRAY(i32, 8)                   /* array_i32_8: its 8 elements in a struct */

array_i32_8 gains = array_i32_8_zero();
if (!array_i32_8_set(&gains, 3, 42)) { /* index out of range */ }
i32 g = 0;
if (!array_i32_8_get(&gains, 5, &g)) { /* index out of range; g unchanged */ }
```
> Buys you: a type whose length is part of it: a function that takes
> `const array_i32_8*` takes exactly 8 elements. `array_i32_8_zero()`
> returns every element 0, so none is read before it is written, and
> `_get` and `_set` return `false` for an index past the end instead of
> reading or writing it; their contracts are proved by WP (VERIFY-052).
> The generators come in that order, each once per program (see
> [`typedef`](#c-typedef), case 2).

</details>

<details>
<summary><b>3 — A variable-length array</b></summary>

```c
/* RAW — its size comes from run time and its storage from the stack,
   with no check that it fits */
void smooth(usize n) {
    f64 samples[n];                    /* n = 1000000 overflows the stack */
    /* ... */
}
```
```c
/* SAFE — take the storage from an arena: a size that does not fit is a
   NULL you test, not a stack overflow */
bool smooth(Arena* scratch, usize n) {
    f64* samples = arena_alloc_array(scratch, f64, n);  /* NULL if it does not fit */
    if (samples == NULL) {
        return false;
    }
    /* ... samples[0] .. samples[n - 1] ... */
    return true;
}
```
> Buys you: the limit is the arena's capacity, which you chose, checked at
> each allocation, the size's multiplication guarded against overflow.
> A VLA's limit is the stack's, which the program cannot see. MISRA C:2012
> rule 18.8 forbids VLAs.

</details>

<details>
<summary><b>4 — A list: an array and its count, kept by hand</b></summary>

```c
/* RAW — the count lives apart from the array, and each place that adds an
   element must test it */
i32 readings[32];
usize n = 0;
readings[n++] = value;                 /* the 33rd is written past the end */
```
```c
/* SAFE — the array, its count and its size in one object */
#include "data/vec/vec.h"
CANON_OPTION(i32)                      /* once, at file scope: vec.h names option_i32 */
DEFINE_VEC(static inline, i32)         /* once: vec_i32 */

i32 storage[32];
vec_i32 readings = vec_i32_init(storage, 32u);
if (!vec_i32_try_push(&readings, value)) { /* full: nothing is written */ }
for (usize i = 0; i < vec_i32_len(&readings); i++) {
    use(*vec_i32_at(&readings, i));
}
```
> Buys you: a push onto a full list that fails, not a write past the
> array, and no heap: the storage is yours. `vec_i32_push` returns a
> Result that says why; `_pop`, `_insert`, `_remove` and `_clear` keep the
> count right. A list that has to grow is
> [`malloc`](#c-heap)'s case 3.

</details>

<details>
<summary><b>5 — A queue: a ring buffer by hand</b></summary>

```c
/* RAW — when head and tail are equal the ring is empty, or full: the 64th
   byte makes a full ring an empty one */
u8 ring[64];
usize head = 0, tail = 0;
ring[tail] = byte;
tail = (tail + 1u) % 64u;
```
```c
/* SAFE — first in, first out; full and empty are told apart */
#include "data/queue.h"
CANON_OPTION(u8)                       /* once each, at file scope, in this order */
DEFINE_DEQUE(static inline, u8)        /* queue.h is built on deque.h */
DEFINE_QUEUE(static inline, u8)

u8 storage[64];
queue_u8 waiting;
queue_u8_init(&waiting, storage, 64u);
if (!queue_u8_try_enqueue(&waiting, byte)) { /* full: the byte is not taken */ }
option_u8 next = queue_u8_dequeue_option(&waiting);
if (option_u8_is_some(next)) { use(option_u8_unwrap(next)); }
```
> Buys you: all 64 places used, and a "full" and an "empty" you test.
> `deque.h` alone puts in and takes out at both ends. A ring between an
> interrupt or a second thread and this one is shared memory: these forms
> are for one thread, and need a lock around them there
> ([How to use this cheatsheet](#how-to-use-this-cheatsheet)).

</details>

<details>
<summary><b>6 — A stack: an array and its top, kept by hand</b></summary>

```c
/* RAW — a pop of an empty stack reads levels[-1], a push onto a full one
   writes past the end */
i32 levels[16];
int top = 0;
levels[top++] = level;
level = levels[--top];
```
```c
/* SAFE — last in, first out; full and empty are tested for you */
#include "data/stack.h"
CANON_OPTION(i32)                      /* once each, at file scope, in this order */
DEFINE_VEC(static inline, i32)         /* stack.h is built on vec.h */
DEFINE_STACK(static inline, i32)

i32 storage[16];
stack_i32 levels;
stack_i32_init(&levels, storage, 16u);
if (!stack_i32_try_push(&levels, level)) { /* full: nothing is written */ }
option_i32 last = stack_i32_pop_option(&levels);
if (option_i32_is_some(last)) { use(option_i32_unwrap(last)); }
```
> Buys you: neither end of the array can be passed. `stack_i32_peek` reads
> the top and leaves it there.

</details>

<details>
<summary><b>7 — The smallest first: an array sorted again and again</b></summary>

```c
/* RAW — the whole array sorted for each new deadline, to take the first */
due[n++] = deadline;                   /* and nobody asked whether it fits */
qsort(due, n, sizeof due[0], compare_u32);
next = due[0];
```
```c
/* SAFE — a priority queue: the smallest is always at hand */
#include "data/priority_queue.h"
CANON_OPTION(u32)                      /* once each, at file scope */
DEFINE_PRIORITY_QUEUE(u32)             /* pq_u32 */

u32 storage[32];
pq_u32 due;
pq_u32_init(&due, storage, 32u, algo_cmp_u32, NULL);
if (!pq_u32_push(&due, deadline)) { /* full: nothing is written */ }
u32 next = 0;
if (pq_u32_pop(&due, &next)) { use(next); }   /* false when it is empty */
```
> Buys you: a push and a pop of about log2(n) steps each, where a sort
> visits every element, and no heap. The comparator sets the order: one
> that swaps its arguments takes the largest first.

</details>

<details>
<summary><b>8 — A table searched by a key</b></summary>

```c
/* RAW — each lookup walks the array, and "not found" is a value that a
   record may hold, too */
typedef struct { u64 id; i32 score; } Entry;
i32 score_of(const Entry* table, usize n, u64 id) {
    for (usize i = 0; i < n; i++) {
        if (table[i].id == id) { return table[i].score; }
    }
    return -1;
}
```
```c
/* SAFE — hashmap.h, told its key and value before it is included */
static u64 hash_id(const u64* key, void* ctx) {
    u64 h = *key * 11400714819323198485u;
    (void)ctx;
    h ^= h >> 32;                      /* the slot is taken from the low bits */
    return (h == 0u) ? 1u : h;         /* 0 marks an empty slot */
}
static bool same_id(const u64* a, const u64* b, void* ctx) {
    (void)ctx;
    return *a == *b;
}
#define HASHMAP_KEY_TYPE u64
#define HASHMAP_VAL_TYPE i32
#define HASHMAP_HASH_FN  hash_id
#define HASHMAP_EQ_FN    same_id
#include "data/hashmap/hashmap.h"

hashmap_slot slots[64];
hashmap scores;                        /* 64, a power of two: room for 48 */
result__Bool_Error r = hashmap_init(&scores, bytes_from(slots, sizeof slots), 64u, NULL);
if (result__Bool_Error_is_err(r)) { return false; }
r = hashmap_insert(&scores, &id, &score);   /* or replaces the score it had */
if (result__Bool_Error_is_err(r)) { return false; }   /* full */
const i32* found = hashmap_get_or_null(&scores, &id);
if (found != NULL) { use(*found); }
```
> Buys you: a lookup that does not walk the table, and a "not found" that
> is no value. The storage is yours, no heap; a quarter of it stays free,
> and a map at that limit refuses a new key, not a new value for one it
> has. The pointer holds until the map changes; `hashmap_get` returns a
> copy, in an Option.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-strlit"></a>
## `String literal` / `char[]`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `slice.h` (`str_t`, a pointer with its length) and `str.h`
> (`cstr_copy_into`), so:
> ```c
> #include "core/slice.h"
> #include "util/str/str.h"
> ```

Three failure modes of a string's storage. The string functions themselves
(`strcat`, `strlen`, `atoi`, …) are [`String functions`](#c-str)'.

<details>
<summary><b>1 — Writing to a string literal</b></summary>

```c
/* RAW — a literal may be read-only storage: writing to it is undefined
   behavior, and C lets a plain char* point at it */
char* greeting = "hello";
greeting[0] = 'H';                     /* often a crash, sometimes silent */
```
```c
/* SAFE — const for the literal; an array of your own for a string you change */
const char* greeting = "hello";        /* greeting[0] = 'H' does not compile */
char name[] = "hello";                 /* a copy, 6 bytes, yours to change */
name[0] = 'H';
```
> Buys you: the compiler rejects the write. GCC's `-Wwrite-strings` makes
> each literal `const char[]`, so that binding one to a plain `char*` warns
> as well.

</details>

<details>
<summary><b>2 — An array with no room for the terminator</b></summary>

```c
/* RAW — legal C, and not a string: the 3 leaves no room for '\0', so
   strlen and printf("%s") read past the array */
char code[3] = "abc";
usize n = strlen(code);                /* reads past code[2] */
```
```c
/* SAFE — let the compiler count; and pass a view, which keeps the length */
char code[] = "abc";                   /* 4 bytes, the '\0' counted */
str_t v = str_from_cstr(code);         /* v.len == 3, found once */
bool is_abc = str_equal(v, str_from_cstr("abc"));
```
> Buys you: an array that always holds its terminator, and a length found
> once. `str_t` (`slice.h`) carries its length, so the functions that take
> one read `v.len` bytes and never look for a `'\0'`; `str_from(p, n)`
> makes one from bytes with no terminator at all. `str_view.h` has more of
> them.

</details>

<details>
<summary><b>3 — Copying into a fixed buffer</b></summary>

```c
/* RAW — strcpy writes past name when input is longer than 15 characters */
char name[16];
strcpy(name, input);
```
```c
/* SAFE — all or nothing: false, and name unchanged, if input does not fit */
char name[16] = "";
if (!cstr_copy_into(name, sizeof name, input)) {
    /* too long: report it, or shorten it on purpose */
}
```
> Buys you: the bound is the buffer's own size, taken where it is defined,
> and a copy that does not fit does not happen, so `name` stays a string.
> `cstr_copy_into` (`str.h`) refuses a `NULL` for either pointer. `strncpy`
> is not the fix: it leaves no `'\0'` when the source is too long.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-widths"></a>
## `Integer types & widths`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `checked.h` (`checked_mul_u32`) and `contract.h` (`require_msg`),
> each of which pulls in `types.h` (the aliases and their limits), so:
> ```c
> #include "core/primitives/checked.h"
> #include "core/primitives/contract.h"
> ```

Choosing a width is [`Variable definition`](#c-var)'s case 2, and
narrowing a value into one its case 3. These are the conversions C makes
without being asked.

<details>
<summary><b>1 — char for bytes</b></summary>

```c
/* RAW — char's signedness is the platform's: where char is signed, a byte
   0xFF reads as -1 and this test is never true */
char b = buf[i];
if (b == 0xFF) { /* ... */ }
```
```c
/* SAFE — u8 for bytes; char for text only */
u8 b = buf[i];                         /* buf is a u8* */
if (b == 0xFFu) { /* ... */ }          /* 0 .. 255 on every target */
```
> Buys you: one meaning on every target. `char` is signed on x86 and on
> Apple's and Windows' Arm, unsigned on Arm's Linux and bare-metal ABIs,
> RISC-V, PowerPC and the MSP430; CI's notices name each target's.
> Canon-C's byte views (`bytes_t`, `cbytes_t`) hold `u8`.

</details>

<details>
<summary><b>2 — Arithmetic done in int</b></summary>

```c
/* RAW — u16 operands are promoted to int, so 65535 * 65535 overflows a
   32-bit int, undefined behavior, before the result is widened */
u16 w = 65535;
u16 h = 65535;
u32 area = w * h;
```
```c
/* SAFE — widen first, then check the product */
u32 area = 0;
if (!checked_mul_u32((u32)w, (u32)h, &area)) {
    /* does not fit in u32 */
}
```
> Buys you: unsigned arithmetic at the width you name, and its overflow
> reported. C promotes every operand narrower than `int` to `int` before
> the operation (`u8`, `u16`, `i8`, `i16` where `int` is 32 bits), so the
> promotion, not the declared type, decides whether an expression can
> overflow. Where `int` is 16 bits (MSP430, AVR) `u16` is not promoted,
> and the same product wraps without a word instead.

</details>

<details>
<summary><b>3 — Signed and unsigned in one comparison</b></summary>

```c
/* RAW — n converts to usize: (usize)-1 is the largest usize, so the test
   is false for every len */
int   n   = -1;
usize len = 4;
if (n < len) { /* ... */ }             /* never taken */
```
```c
/* SAFE — test the sign first; then the conversion is exact */
if (n >= 0 && (usize)n < len) { /* ... */ }
```
> Buys you: the comparison means what it says. GCC and Clang report the
> RAW form (`-Wsign-compare`, in `-Wextra`), which Canon-C's own builds
> make an error.

</details>

<details>
<summary><b>4 — A shift of a signed constant</b></summary>

```c
/* RAW — 1 is an int: 1 << 31 is undefined where int is 32 bits, and any
   shift by bit >= 32 is undefined too */
u64 mask = 1 << bit;
```
```c
/* SAFE — shift a constant of the result's width, the count stated */
require_msg(bit < 64u, "mask: bit out of range");
u64 mask = (u64)1u << bit;
```
> Buys you: the shift done in `u64`, defined for counts 0 to 63, and the
> count's limit a contract. For flags, `bits_set`, `bits_test` and the
> rest of [`Bitwise`](#c-bitwise) do this for you.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-float"></a>
## `Floating-point types`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `types.h` (`f32`, `f64`), `compare.h` (case 2's refusal),
> `contract.h` (`require_msg`), so:
> ```c
> #include "core/primitives/compare.h"
> #include "core/primitives/contract.h"
> ```

`f32` and `f64` are `float` and `double`; `types.h` refuses a target where
`double` is not 8 bytes, as AVR's GCC makes it by default (build with
`-mdouble=64`). Three failure modes; ordering floats, NaN included, is
[`Comparison`](#c-compare)'s case 2.

<details>
<summary><b>1 — Exact equality</b></summary>

```c
/* RAW — 0.1 + 0.2 is 0.30000000000000004 in binary64: equality of computed
   values is rarely true, and a NaN equals nothing, itself included */
f64 x = 0.1 + 0.2;
if (x == 0.3) { /* ... */ }            /* false */
```
```c
/* SAFE (no Canon-C form) — compare within the tolerance your problem sets */
f64 diff = x - 0.3;
if (diff < 0.0) { diff = -diff; }
if (diff <= 1e-9) { /* ... */ }        /* a NaN x fails this test too */
```
> Buys you: a test that means "close enough", by a measure you chose. Canon-C
> has no tolerance of its own to offer: an absolute one suits values near
> a known scale, a relative one values of any size. GCC's and Clang's
> `-Wfloat-equal` reports each `==` between floats.

</details>

<details>
<summary><b>2 — Fast math</b></summary>

```c
/* RAW — under -ffast-math, -Ofast or -ffinite-math-only the compiler may
   assume no NaN or infinity exists, and delete this test */
if (x != x) { /* x is NaN */ }
```
```c
/* SAFE — build without finite math, so that a NaN test stays */
#include <math.h>
if (isnan(x)) { /* x is NaN */ }
```
> Buys you: a NaN test the compiler keeps. `compare.h`'s float comparators
> and `random.h`'s floats rely on NaN and infinity existing, so under
> `__FINITE_MATH_ONLY__` both stop the build with an `#error`; define
> `CANON_ALLOW_FINITE_MATH` to build anyway, knowing which tests the
> compiler may delete. CI checks the refusal at every header.

</details>

<details>
<summary><b>3 — Converting to an integer</b></summary>

```c
/* RAW — converting a value outside the integer's range, or a NaN, is
   undefined behavior, not a clamp */
f64 reading = sensor();
u32 counts = (u32)reading;             /* 5e9, -1.0 or NaN: undefined */
```
```c
/* SAFE (no Canon-C form) — check the range first; a NaN fails both tests */
require_msg(reading >= 0.0 && reading < 4294967296.0,
            "reading out of u32 range");
u32 counts = (u32)reading;             /* truncated toward zero */
```
> Buys you: a conversion that only happens in range. The upper bound is
> 2^32, the first value that does not fit, which a `double` holds exactly.
> Canon-C has no checked conversion from a float to an integer, and needs
> none: this test, before the cast, is the form.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-typedef"></a>
## `typedef`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `ownership.h` (`borrowed`), `option.h` (`CANON_OPTION`), so:
> ```c
> #include "core/ownership.h"
> #include "semantics/option/option.h"
> ```

A typedef that names a width is [`Variable definition`](#c-var)'s case 2:
`types.h`'s aliases. Two failure modes remain.

<details>
<summary><b>1 — A typedef that hides a pointer</b></summary>

```c
/* RAW — the * is inside the typedef: const NodeRef is a const pointer to a
   node the callee may change, not a pointer to a const node */
typedef struct Node* NodeRef;
usize depth(const NodeRef n);          /* n->next = NULL compiles */
```
```c
/* SAFE — typedef the struct; write the * where it is used */
typedef struct Node { struct Node* next; u32 value; } Node;
usize depth(borrowed(const Node*) n);  /* the node is read-only */
```
> Buys you: a qualifier that means what it seems to. `borrowed(T)` is `T`:
> it says the callee uses the node and neither keeps nor frees it
> (`ownership.h`'s `owned`, `borrowed`, `moved` and `dropped`). CERT
> DCL05-C asks for typedefs of non-pointer types only.

</details>

<details>
<summary><b>2 — A Canon-C type made in more than one place</b></summary>

```c
/* RAW — each header makes option_u32; a file that includes both defines
   the type and its functions twice, and does not compile */
/* a.h */  CANON_OPTION(u32)
/* b.h */  CANON_OPTION(u32)
```
```c
/* SAFE — make each type once, in a header of your own with an include
   guard, and include that header wherever the type is used */
#ifndef MY_TYPES_H
#define MY_TYPES_H
CANON_OPTION(u32)
#endif
```
> Buys you: one definition per program. `CANON_OPTION(T)`,
> `CANON_RESULT(T, E)`, `DEFINE_SLICE(T)`, `DEFINE_ARRAY(T, N)` and the
> other generators each make a typedef and its functions; the README's
> Usage keeps its own in `my_types.h`.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-qualifiers"></a>
## `const` / `volatile` qualifiers

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `str.h` (`cstr_copy_into`), which pulls in `ownership.h`
> (`borrowed`), so:
> ```c
> #include "util/str/str.h"
> ```

<details>
<summary><b>1 — A read-only parameter without const</b></summary>

```c
/* RAW — the parameter says the function may write the string: a caller
   with a const string, or a literal, must cast to call it */
usize count_spaces(char* s);
```
```c
/* SAFE — const for what the function only reads */
usize count_spaces(borrowed(const char*) s) {
    usize n = 0;
    for (usize i = 0; s != NULL && s[i] != '\0'; i++) {
        if (s[i] == ' ') { n++; }
    }
    return n;
}
```
> Buys you: the compiler holds the function to reading, and any caller may
> pass anything, a literal included, without a cast. `borrowed` adds that
> the function keeps nothing it was given.

</details>

<details>
<summary><b>2 — Casting const away to write</b></summary>

```c
/* RAW — writing through a pointer cast from const is undefined behavior
   when the object is const, as a string literal may be */
void capitalize(const char* s) {
    char* w = (char*)s;
    w[0] = 'H';
}
```
```c
/* SAFE (no Canon-C form) — copy into storage you own, and change the copy */
bool capitalize(const char* s, char* out, usize out_size) {
    if (!cstr_copy_into(out, out_size, s)) { return false; }
    if (out[0] >= 'a' && out[0] <= 'z') { out[0] = (char)(out[0] - 'a' + 'A'); }
    return true;
}
```
> Buys you: no write to storage that may be read-only. MISRA C:2012 rule
> 11.8 and CERT EXP05-C forbid the cast; GCC's `-Wcast-qual` reports it.

</details>

<details>
<summary><b>3 — volatile</b></summary>

```c
/* RAW — without volatile the compiler may read the register once, and
   then wait forever */
u32* status = (u32*)(uintptr_t)0x40001000u;
while ((*status & 1u) == 0u) { }
```
```c
/* SAFE (no Canon-C form) — volatile on what hardware or an interrupt
   changes, each access then a load or store the compiler keeps */
volatile u32* const status = (volatile u32*)(uintptr_t)0x40001000u;
while ((*status & 1u) == 0u) { }
```
> Buys you: every read of `*status` is a real one. `volatile` is not
> atomicity: a value an interrupt and a task share still needs the
> kernel's or C11's synchronization (see `docs/thread-safety.md`). Canon-C's
> functions take pointers without `volatile`: passing a `volatile u8*`
> where a `const u8*` is expected discards the qualifier, a diagnostic,
> and reading the object through a pointer without `volatile` is undefined
> behavior (C99 6.7.3, CERT EXP32-C). Copy the data out with volatile reads
> first, then pass the copy.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-restrict"></a>
## `restrict` qualifier

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form. This entry is guidance, not a wrapper. Its SAFER form
> uses `mem_move` (`memory.h`, which pulls in `types.h`), so:
> ```c
> #include "core/memory.h"
> ```

`restrict` is a *promise to the compiler* that, for the lifetime of the pointer,
the object it points to is accessed only through that pointer. The compiler
trusts the promise and optimizes on it. If the promise is false — the regions
actually alias — the result is undefined behavior, with no diagnostic and often
no symptom until an optimization level changes.

```c
/* RAW — the promise is the danger. If src and dst overlap, this is UB,
   silently, and only on the builds where the optimizer acts on restrict. */
void copy(u8* restrict dst, const u8* restrict src, usize n) {
    for (usize i = 0; i < n; i++) dst[i] = src[i];
}
```
```c
/* SAFER — drop restrict; if regions may overlap, use the form that handles it */
void copy(u8* dst, const u8* src, usize n) {
    mem_move(dst, src, n);   /* mem_move is overlap-correct; see the mem entry */
}
```
> Why no wrapper: `restrict` carries no runtime representation — there is
> nothing for Canon-C to check or prove. WP cannot verify a no-alias promise it
> is simply told to trust, and a wrong promise is exactly the kind of UB the
> rest of this library exists to remove. The honest guidance is: **prefer not to
> use `restrict`** in code you intend to verify. If a hot path genuinely needs
> it, isolate it, document the non-aliasing precondition explicitly, and treat
> that function as a manually-reviewed deviation — not verification-ready.
> For the common case where you reached for `restrict` to signal "these don't
> overlap" around a copy, [`mem_copy`](#c-mem) (overlap-rejecting) or `mem_move`
> (overlap-correct) expresses the intent without the open-ended promise.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-storage"></a>
## `Storage classes (static, extern, register, auto)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`require_msg`, case 2), so:
> ```c
> #include "core/primitives/contract.h"
> ```

Three failure modes, and two keywords with no use.

<details>
<summary><b>1 — A file's own helper without static</b></summary>

```c
/* RAW — without static the helper has external linkage: another file's
   function of the same name clashes at link time, or, from a library,
   quietly replaces it */
u32 checksum_byte(u32 acc, u8 b) { return acc + b; }
```
```c
/* SAFE — static for everything one file uses alone */
static u32 checksum_byte(u32 acc, u8 b) { return acc + (u32)b; }
```
> Buys you: a name that is the file's own. MISRA C:2012 rules 8.7 and 8.8.
> Canon-C's own functions are `static inline` in its headers: each file
> that includes one gets its own copy, and no name reaches the linker.

</details>

<details>
<summary><b>2 — State kept in a function</b></summary>

```c
/* RAW — the count lives in the function: one for every caller, and wrong
   once two tasks, or a task and an interrupt, call it */
u32 next_id(void) {
    static u32 counter = 0;
    return ++counter;
}
```
```c
/* SAFE — the state in a struct the caller owns, and passes */
typedef struct IdSource { u32 next; } IdSource;

u32 next_id(IdSource* src) {
    require_msg(src != NULL, "next_id: src is NULL");
    src->next++;
    return src->next;
}
```
> Buys you: state visible at every call, one per owner, so that a test
> makes a fresh one and two tasks each keep their own.

</details>

<details>
<summary><b>3 — An extern declared by hand</b></summary>

```c
/* RAW — each file declares the object for itself: nothing checks the
   declarations against the definition, and a mismatch is undefined */
/* a.c */  u32 rx_count = 0;
/* b.c */  extern u16 rx_count;        /* the wrong type, and it links */
```
```c
/* SAFE — declare it once, in a header; the defining file includes it too */
/* counters.h */
extern u32 rx_count;
/* counters.c, which includes counters.h */
u32 rx_count = 0;                      /* checked against the declaration */
```
> Buys you: one declaration, which the compiler checks the definition
> against. MISRA C:2012 rules 8.4 and 8.5, CERT DCL40-C.

</details>

**`register` and `auto`**: no Canon-C form, and none needed: do not write
them. `register` forbids taking the variable's address and gives a modern
compiler nothing; `auto` is what a local variable already is, and since
C23 it means a deduced type.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-init"></a>
## `Designated & compound initializers`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `slice.h` (`bytes_from`, case 2), so:
> ```c
> #include "core/slice.h"
> ```

<details>
<summary><b>1 — A positional initializer</b></summary>

```c
/* RAW — positional: reorder the struct's fields, or add one in the
   middle, and the initializer assigns the wrong values without a word */
typedef struct UartConfig { u32 baud; u8 data_bits; u8 stop_bits; bool parity; } UartConfig;
UartConfig cfg = { 115200, 8, 1, false };
```
```c
/* SAFE — designated: each value names its field, and the fields not named
   are zero */
UartConfig cfg = { .baud = 115200, .data_bits = 8, .stop_bits = 1 };
```
> Buys you: an initializer that follows the struct's changes. A field not
> named is initialized as a static object is: zero, `false`, `NULL`.

</details>

<details>
<summary><b>2 — A struct filled field by field</b></summary>

```c
/* RAW — filled field by field: a field forgotten is read uninitialized,
   and nothing checks that the fields agree */
bytes_t view;
view.ptr = buf;
view.len = len;                        /* buf may be NULL with len > 0 */
```
```c
/* SAFE — the type's own constructor, which checks what its fields must
   agree on */
bytes_t view = bytes_from(buf, len);   /* refuses a NULL buf with len > 0 */
```
> Buys you: the type's invariant checked where the value is made, here
> `ptr != NULL || len == 0`. Canon-C's types each have theirs:
> `bytes_from`, `slice_T_from`, `str_from`, `arena_init` and the
> rest; prefer them to assigning the fields.

</details>

<details>
<summary><b>3 — A pointer to a compound literal</b></summary>

```c
/* RAW — a compound literal in a block lives until the block ends, and
   the pointer outlives it */
const u8* table = NULL;
if (fast) {
    table = (const u8[]){ 1, 2, 4, 8 };
}
use_table(table);                      /* dangling */
```
```c
/* SAFE — data that outlives a block gets a name with that lifetime */
static const u8 FAST_TABLE[] = { 1, 2, 4, 8 };
const u8* table = FAST_TABLE;          /* valid for the whole program */
```
> Buys you: a pointer whose object lives as long as it does. A compound
> literal used within its block, or passed by value, is fine:
> `configure((UartConfig){ .baud = 9600 })`.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-struct"></a>
## `struct`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `ownership.h` (`owned`, `borrowed`, `CANON_DROP_IF`), which pulls
> in `contract.h` (`require_msg`) and `types.h`, so:
> ```c
> #include "core/ownership.h"
> ```

Three failure modes of a struct's fields. Initializing one is
[`Designated & compound initializers`](#c-init)'.

<details>
<summary><b>1 — Fields that must agree, set by anyone</b></summary>

```c
/* RAW — any code can make lo greater than hi, so every function that reads
   a Range checks it again, or trusts it */
typedef struct Range { u32 lo; u32 hi; } Range;
Range r = { .lo = 10, .hi = 5 };
```
```c
/* SAFE — one function makes a Range, and checks what its fields must agree on */
typedef struct Range { u32 lo; u32 hi; } Range;

Range range_make(u32 lo, u32 hi) {
    require_msg(lo <= hi, "range_make: lo > hi");
    Range r = { .lo = lo, .hi = hi };
    return r;
}
```
> Buys you: the invariant checked once, where a value is made, as Canon-C's
> own types are (`bytes_from`, `slice_T_from`, `arena_init`). C cannot stop
> other code from writing the fields; where no other file should, declare
> the type opaque, `typedef struct Range Range;` in the header and the
> fields in its `.c` file, and only its functions can make one.

</details>

<details>
<summary><b>2 — A pointer field nobody says who frees</b></summary>

```c
/* RAW — nothing says whether a Message frees its text: two owners free it
   twice, or none frees it */
typedef struct Message { char* text; const Config* cfg; } Message;
```
```c
/* SAFE — ownership in the field's type: a Message frees text, and only reads cfg */
typedef struct Message {
    owned(char*) text;                 /* freed by message_free */
    borrowed(const Config*) cfg;       /* lent; never freed here */
} Message;

void message_free(Message* m) {
    require_msg(m != NULL, "message_free: m is NULL");
    CANON_DROP_IF(m->text, free);      /* frees it, then sets it to NULL */
}
```
> Buys you: who frees what, written where the type is defined. `owned` and
> `borrowed` expand to their argument: the compiler checks nothing, a
> reader and a reviewer see the rule. `CANON_DROP_IF` frees and sets the
> pointer to `NULL` in one step, so a second call frees nothing.

</details>

<details>
<summary><b>3 — Comparing structs with memcmp</b></summary>

```c
/* RAW — memcmp compares the padding too, whose bytes are unspecified: two
   equal Points can compare unequal */
typedef struct Point { u8 tag; u32 x; } Point;   /* padding after tag: 3 bytes on most targets */
bool same = memcmp(&a, &b, sizeof(Point)) == 0;
```
```c
/* SAFE — compare the fields, in a function of the type's own */
typedef struct Point { u8 tag; u32 x; } Point;

bool point_equal(const Point* a, const Point* b) {
    require_msg(a != NULL && b != NULL, "point_equal: NULL point");
    return a->tag == b->tag && a->x == b->x;
}
```
> Buys you: equality of the values, not of the bytes (CERT EXP42-C).
> Canon-C's `mem_equal` compares bytes: right for byte buffers, wrong for a
> struct with padding.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-union"></a>
## `union`

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form for a union itself. Its forms use `contract.h`
> (`unreachable_msg`) and `memory.h` (`mem_copy`), which pulls in
> `contract.h`, so:
> ```c
> #include "core/memory.h"
> ```

A union's members share storage, and nothing records which one was
written last; MISRA C:2012 rule 19.2 advises against the keyword. Its two
uses, and their forms:

<details>
<summary><b>1 — One of several kinds of value</b></summary>

```c
/* RAW — nothing records which member holds the value, so a reader can take
   an int's bits for a float */
typedef union Value { i32 i; f32 f; } Value;
Value v;
v.i = 42;
f32 g = v.f;                           /* the wrong member */
```
```c
/* SAFE (no Canon-C form) — a tag beside the union, set with it and checked
   before each read */
typedef enum ValueKind { VALUE_INT, VALUE_FLOAT } ValueKind;
typedef struct Value {
    ValueKind kind;
    union { i32 i; f32 f; } as;
} Value;

f32 value_as_float(const Value* v) {
    require_msg(v != NULL, "value_as_float: v is NULL");
    switch (v->kind) {
        case VALUE_FLOAT: return v->as.f;
        case VALUE_INT:   return (f32)v->as.i;
        default:          unreachable_msg("value_as_float: unknown kind");
    }
    return 0.0f;
}
```
> Buys you: a reader that knows what it holds. Where the kinds are "a value
> or an error" or "a value or none", Canon-C's `CANON_RESULT` and
> `CANON_OPTION` are this tagged form already, their reads checked (see
> [`return`](#c-return)).

</details>

<details>
<summary><b>2 — Reading an object's bytes as another type</b></summary>

```c
/* RAW — through a cast pointer this breaks the aliasing rules, undefined
   behavior; through a union C allows it, and the value is the
   representation's */
u32 bits = *(u32*)&f;                  /* f: an f32 */
```
```c
/* SAFE — copy the bytes: defined for any object, and a compiler makes it
   one move */
u32 bits = 0;
mem_copy(&bits, &f, sizeof bits);      /* types.h pins f32 at 4 bytes */
```
> Buys you: defined behavior, at no cost once optimized. `mem_copy`
> (`memory.h`) is `memcpy` that refuses `NULL` and overlap.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-enum"></a>
## `enum`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`require_msg`), which pulls in `types.h`, so:
> ```c
> #include "core/primitives/contract.h"
> ```

Two failure modes. A `switch` on an enum, and its `default`, are
[`switch`](#c-switch)'s.

<details>
<summary><b>1 — An integer made an enum without a check</b></summary>

```c
/* RAW — any int converts to an enum, 7 included: each switch on mode then
   meets a value it does not name */
Mode mode = (Mode)byte_from_wire;
```
```c
/* SAFE — check the integer against the enum's range, then convert */
typedef enum Mode { MODE_OFF = 0, MODE_ON = 1, MODE_AUTO = 2, MODE_COUNT_ } Mode;

bool mode_from_byte(u8 b, Mode* out) {
    require_msg(out != NULL, "mode_from_byte: out is NULL");
    if (b >= (u8)MODE_COUNT_) { return false; }
    *out = (Mode)b;
    return true;
}
```
> Buys you: only named values become a Mode. A byte from outside the
> program (a wire, a file) is an input to check, so the answer is `false`,
> not a contract; the last name, `MODE_COUNT_`, keeps the range current as
> names are added.

</details>

<details>
<summary><b>2 — An enum in data that leaves the program</b></summary>

```c
/* RAW — an enum's size is the compiler's choice (C99 6.7.2.2), and GCC's
   -fshort-enums changes it: a record one build writes, another misreads */
typedef struct Record { Mode mode; u32 value; } Record;
```
```c
/* SAFE — a fixed width where the data leaves; the enum inside the program */
typedef struct Record { u8 mode; u32 value; } Record;   /* mode_from_byte reads it */
```
> Buys you: a layout every build agrees on. The byte becomes a `Mode`
> through case 1's check, on the way in.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-bitfield"></a>
## `Bitfields`

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form for bit-fields. Case 1's form uses `bits.h` (`bits_set`,
> `bits_test`), so:
> ```c
> #include "core/primitives/bits.h"
> ```

The order of bit-fields within their unit, their padding, and whether a
plain `int` bit-field is signed are each the implementation's (C99
6.7.2.1); MISRA C:2012 rules 6.1 and 6.2 restrict them.

<details>
<summary><b>1 — A register or a wire format as bit-fields</b></summary>

```c
/* RAW — whether ready is bit 0 or bit 31 is the compiler's choice */
typedef struct Status {
    unsigned ready : 1;
    unsigned error : 1;
    unsigned count : 6;
} Status;
```
```c
/* SAFE (no Canon-C form) — an integer, its bits named as the datasheet
   numbers them */
enum { STATUS_READY = 0, STATUS_ERROR = 1, STATUS_COUNT_SHIFT = 2 };

u64 status = 0;
status = bits_set(status, STATUS_READY);
bool ready = bits_test(status, STATUS_READY);
u32 count = (u32)((status >> STATUS_COUNT_SHIFT) & 0x3Fu);   /* 6 bits */
```
> Buys you: a layout the code states. `bits.h`'s functions take a `u64`
> and check the bit number; for a 32-bit register, convert the result
> back with `(u32)`.

</details>

<details>
<summary><b>2 — A one-bit field of a signed type</b></summary>

```c
/* RAW — where int bit-fields are signed, a 1-bit field holds 0 and -1:
   this is never true */
struct Flags { int dirty : 1; } f;
if (f.dirty == 1) { /* ... */ }
```
```c
/* SAFE (no Canon-C form) — unsigned, if a bit-field at all; in memory only,
   never as a layout */
struct Flags { unsigned dirty : 1; } f = { 0 };
f.dirty = 1u;
```
> Buys you: a field that holds the values it is given (MISRA C:2012 rule
> 6.2). For a layout, use case 1.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-flexarray"></a>
## `Flexible array member`

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form. The form below uses `memory.h` (`mem_alloc`), which
> pulls in `checked.h` (`checked_add`), so:
> ```c
> #include "core/memory.h"
> ```

MISRA C:2012 rule 18.7 forbids flexible array members. Where a format needs
one, the hazard is the size of its allocation.

```c
/* RAW — sizeof(Packet) + n can wrap, and then the allocation is smaller
   than the writes that follow */
typedef struct Packet { usize len; u8 data[]; } Packet;
Packet* p = malloc(sizeof(Packet) + n);
p->len = n;
```
```c
/* SAFE (no Canon-C form) — the size by checked arithmetic, the allocation
   tested */
typedef struct Packet { usize len; u8 data[]; } Packet;

Packet* packet_new(usize n) {
    usize size = 0;
    if (!checked_add(sizeof(Packet), n, &size)) { return NULL; }
    Packet* p = mem_alloc(size);
    if (p == NULL) { return NULL; }
    p->len = n;
    return p;
}
```
> Buys you: no allocation smaller than its writes. `checked_add` reports the
> wrap that `+` hides. Without a flexible member, a struct that holds a
> `bytes_t` view of storage allocated apart (an arena's, say) carries its
> length the same way and meets rule 18.7.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-arith"></a>
## `Arithmetic (+ - * / %)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `checked.h` (`checked_add`, `checked_sub`, `checked_mul`,
> `checked_div`, `checked_mod`, signed/typed variants). Pulls in `types.h`
> alone (Tier 0 since VERIFY-141), so:
> ```c
> #include "core/primitives/checked.h"
> ```
> To clamp instead of failing: `saturating.h` (`saturating_add_u8` …
> `saturating_mul_isize`, every width, both signs; case 4 below). It too
> pulls in `types.h` alone (Tier 0).

Raw integer arithmetic can overflow or divide by zero. For **signed** operands
that is undefined behavior — the compiler may assume it never happens and
delete the checks around it. For **unsigned** it wraps silently (defined, but
almost always a bug). Each checked op does the operation only if it is safe,
writes the result through an out-parameter, and returns `true`/`false`.

<details>
<summary><b>1 — Add / subtract / multiply (overflow)</b></summary>

```c
/* RAW — signed overflow is UB; unsigned silently wraps. Either way the
   result is wrong and nothing tells you. */
usize total = count * elem_size;     /* wraps small if it overflows */
isize sum   = a + b;                 /* UB if a + b exceeds isize range */
```
```c
/* SAFE — do the op only if it fits; branch on the boolean result */
usize total;
if (!checked_mul(count, elem_size, &total)) {
    return ERROR_OVERFLOW;           /* handle as a value, not a crash */
}

isize sum;
if (!checked_add_isize(a, b, &sum)) {
    return ERROR_OVERFLOW;
}
```
> Buys you: overflow becomes a handleable `false` instead of UB or a silent
> wrap. `checked_add` / `checked_sub` / `checked_mul` operate on `usize`;
> typed variants exist for the unsigned widths (`checked_add_u8` / `_u16` /
> `_u32` / `_u64`, and likewise for sub/mul), and signed for `isize` and `i64`
> (`checked_add_isize`, `checked_add_i64`, and likewise).
>
> There is none for `i8`, `i16` and `i32` (`saturating.h` has them, but it
> clamps; case 4), and none is needed: no sum, difference or product of two of
> them passes `i64`. Compute there (`i64 sum = (i64)a + b;`), then narrow the
> result with a range guard (see [`Variable definition`](#c-var) case 3).
>
> **Critical:** on overflow the function still writes `*result` (with the
> wrapped value, when compiled with builtins) and returns `false`. Always
> check the boolean **before** reading the result — never use `*result`
> blind. The pattern is `if (!checked_op(...)) handle; /* then use result */`.

</details>

<details>
<summary><b>2 — Divide / modulo (divide-by-zero, signed ISIZE_MIN / -1)</b></summary>

```c
/* RAW — division by zero is UB. For signed, ISIZE_MIN / -1 is ALSO UB
   (the true quotient is unrepresentable), even though it looks harmless. */
usize per = total / count;           /* UB if count == 0 */
isize q   = num / den;               /* UB if den == 0, or num==MIN & den==-1 */
```
```c
/* SAFE — both UB cases are detected and reported */
usize per;
if (!checked_div(total, count, &per)) {
    return ERROR_DIV_BY_ZERO;
}

isize q;
if (!checked_div_isize(num, den, &q)) {
    return ERROR_DIV_INVALID;        /* covers zero AND ISIZE_MIN / -1 */
}
```
> Buys you: the divide-by-zero guard, and — for the signed variant — the
> `ISIZE_MIN / -1` overflow case that a hand-written `if (den == 0)` check
> misses entirely. `checked_mod` / `checked_mod_isize` do the same for `%`,
> and `checked_div_i64` / `checked_mod_i64` at `i64`.
> The unsigned `checked_div` / `checked_mod` only fail on a zero divisor; that
> is simple enough you could inline `if (b == 0)`, but they exist so you keep
> one idiom across all five operations.

</details>

<details>
<summary><b>3 — min / max / clamp (double-evaluation trap)</b></summary>

```c
/* RAW / NAIVE — a hand-rolled max macro evaluates its args twice */
#define MAX(a, b) ((a) > (b) ? (a) : (b))
usize n = MAX(i++, limit);           /* i++ happens twice — bug */
```
```c
/* SAFE-ER — checked.h provides the macros, but the same caveat applies:
   pass values with no side effects. */
usize n = checked_max(i, limit);     /* fine: i has no side effect */
usize c = checked_clamp(x, lo, hi);  /* clamp x into [lo, hi] */
```
> Buys you: a named, tested `checked_min` / `checked_max` / `checked_clamp`
> instead of a per-file hand-rolled macro. These are **macros**, so the
> double-evaluation rule still holds — never pass an argument with a side
> effect (`i++`, a function call). Bind it to a variable first.

</details>

<details>
<summary><b>4 — Saturate: clamp to the type's range instead of overflowing</b></summary>

```c
/* RAW — a counter or a sample that wraps: 250 + 10 is 4 in a u8, and a
   16-bit audio sample that overflows flips sign, a loud click. */
hits   = (u8)(hits + 10);            /* wraps past 255 */
sample = (i16)(a + b);               /* implementation-defined past 32767 */
left   = budget - used;              /* wraps to a huge usize below 0 */
```
```c
/* SAFE — the nearest value that fits: the maximum above it, the minimum
   (0 for unsigned) below it. No result to check, no UB for any input. */
#include "core/primitives/saturating.h"
hits   = saturating_add_u8(hits, 10);        /* stops at 255 */
sample = saturating_add_i16(a, b);           /* clips at -32768 / 32767 */
left   = saturating_sub_usize(budget, used); /* never below 0 */
```
> Buys you: `saturating_add_T` / `_sub_T` / `_mul_T` for every `T` of `u8`
> `u16` `u32` `u64` `usize` `i8` `i16` `i32` `i64` `isize`: thirty pure
> functions, each with a contract and a CBMC harness (VERIFY-311). Use it
> where a clipped value is still a right answer (counters, levels, control
> outputs); where overflow means an error, use `checked.h`, whose `false`
> tells you it happened — a saturated value does not.

</details>

<details>
<summary><b>5 — Elapsed time, from two readings of a clock</b></summary>

```c
/* RAW — clock() counts the time the processor gave this program, not the
   time that passed; time() jumps when someone sets the clock */
clock_t t0 = clock();
work();
f64 ms = (f64)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
```
```c
/* SAFE — a clock that only goes forward */
#include "util/stopwatch.h"
Stopwatch sw;
stopwatch_start(&sw);
work();
u64 ms = stopwatch_elapsed_ms(&sw);
```
> Buys you: the time that passed, whatever happens to the date. It needs
> Windows or a POSIX system: on a board without one, the time is your
> timer's.

</details>

<details>
<summary><b>6 — A random number in a range, by rand() %</b></summary>

```c
/* RAW — some numbers come more often than others, RAND_MAX may be 32767,
   and every caller in the program shares one hidden state */
u32 roll = (u32)rand() % 6u + 1u;
```
```c
/* SAFE — each number equally often, from a state of your own */
#include "util/random.h"
Random rng;
random_seed(&rng, seed, 1u);           /* the same seed, the same numbers */
u32 roll = random_range(&rng, 6u) + 1u;   /* 1 to 6 */
```
> Buys you: an even die, and a run you can repeat. Not for keys, tokens
> or anything an attacker must not guess: that is your system's
> generator's.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-incdec"></a>
## `Increment / decrement (++ --)`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `checked.h` (`checked_add_u32`), `saturating.h`
> (`saturating_add_u8`), so:
> ```c
> #include "core/primitives/checked.h"
> #include "core/primitives/saturating.h"
> ```

<details>
<summary><b>1 — A counter that overflows</b></summary>

```c
/* RAW — at its maximum, ++ wraps a u8 to 0 without a word, and is
   undefined behavior for an i32 */
retries++;                             /* retries: u8 */
total++;                               /* total: i32 */
```
```c
/* SAFE — say what happens at the top: stop there, or be told */
retries = saturating_add_u8(retries, 1);     /* stays at 255 */

u32 next = 0;
if (checked_add_u32(events, 1u, &next)) {    /* false at 4294967295 */
    events = next;
} else {
    /* report it */
}
```
> Buys you: the top of the range is a decision, not an accident.
> `saturating.h` stops at the limit, for a count that may stick there;
> `checked.h` reports it, for one that must not.

</details>

<details>
<summary><b>2 — Two changes to one object in one expression</b></summary>

```c
/* RAW — i is changed and read again with no sequence point between:
   undefined behavior */
buf[i] = i++;
x = x++ + 1;
```
```c
/* SAFE — one change per statement */
buf[i] = (u8)i;
i++;
```
> Buys you: an order the language defines. GCC's `-Wsequence-point` and
> Clang's `-Wunsequenced` catch the plain cases; MISRA C:2012 rules 13.2
> and 13.3.

</details>

<details>
<summary><b>3 — Counting an unsigned index down</b></summary>

```c
/* RAW — i >= 0 is always true for an unsigned i: after 0, i-- wraps to the
   largest usize, and the loop reads far out of bounds */
for (usize i = n - 1; i >= 0; i--) { use(buf[i]); }
```
```c
/* SAFE — test before the step: the body sees n - 1 down to 0, and n == 0
   runs nothing */
for (usize i = n; i > 0; i--) {
    use(buf[i - 1]);
}
```
> Buys you: a loop that ends, and runs no iteration for an empty buffer.
> GCC's `-Wtype-limits`, in `-Wextra`, reports the RAW test.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-assign"></a>
## `Assignment & compound assignment (= += ...)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `memory.h`, which pulls in `checked.h` (`checked_add_u8`), so:
> ```c
> #include "core/memory.h"
> ```

<details>
<summary><b>1 — = where == was meant</b></summary>

```c
/* RAW — an assignment, whose value is READY: always true */
if (status = READY) { /* ... */ }
```
```c
/* SAFE — compare; and never use an assignment's value */
if (status == READY) { /* ... */ }
```
> Buys you: the test you meant. `-Wparentheses`, in `-Wall`, reports the
> RAW form; MISRA C:2012 rule 13.4 advises against using an assignment's
> value.

</details>

<details>
<summary><b>2 — A compound assignment that narrows</b></summary>

```c
/* RAW — total += sample adds in int, then converts back to u8: 250 + 10
   leaves 4, without a word */
total += sample;                       /* total, sample: u8 */
```
```c
/* SAFE — the addition at the variable's width, its overflow reported */
u8 next = 0;
if (checked_add_u8(total, sample, &next)) {
    total = next;
} else {
    /* report it; or stop at 255 with saturating_add_u8 */
}
```
> Buys you: no silent wrap at the narrower type.

</details>

<details>
<summary><b>3 — Copying a struct that owns memory</b></summary>

```c
/* RAW — the copy shares a's buffer: freeing each frees it twice */
Buffer b = a;
free(a.data);
free(b.data);
```
```c
/* SAFE — a move: the copy takes ownership, and the source lets go */
Buffer b = a;                          /* b owns the buffer now */
a.data = NULL;                         /* and a no longer does */
a.len  = 0;
free(b.data);                          /* once; free(a.data) frees nothing */
```
> Buys you: one owner at a time. `ownership.h`'s `moved(T)` marks a
> parameter that takes ownership so, and its `CANON_DROP` frees and sets
> the pointer to `NULL` in one step (see [`struct`](#c-struct), case 2).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-bitwise"></a>
## `Bitwise (<< >> & | ^ ~)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `bits.h` (`bits_set`, `bits_clear`, `bits_test`, `bits_extract`,
> `bits_rotl`, `bits_clz`, `bits_popcount`, …). Pulls in `types.h`, so:
> ```c
> #include "core/primitives/bits.h"
> ```

Raw bit manipulation has one dominant UB source: **shifting by an amount ≥ the
type's width**, including the easy-to-miss case where the shifted `1` is a
plain `int`. The `bits_*` functions operate on `u64` and avoid the UB by
construction.

> Concurrency: a `bits_*` call is a pure function of its inputs, but the *flags
> word* you keep and reassign (`flags = bits_set(flags, bit)`) is shared mutable
> state. If two tasks update the same flags word, confine it to one task or guard
> it with a mutex — the read-modify-write is not atomic.

<details>
<summary><b>1 — Set / clear / test / toggle a bit</b></summary>

```c
/* RAW — `1` is an int; `1 << bit` is UB once bit >= 31 (and certainly at
   bit >= width). People write this meaning to touch a high bit and hit UB. */
flags |=  (1 << bit);                /* UB for bit >= 31 */
flags &= ~(1 << bit);
bool on = (flags >> bit) & 1;
```
```c
/* SAFE — named ops on u64; the shift constant is 1ULL internally */
flags   = bits_set(flags, bit);      /* set bit */
flags   = bits_clear(flags, bit);    /* clear bit */
bool on = bits_test(flags, bit);     /* test bit */
flags   = bits_toggle(flags, bit);   /* flip bit */
```
> Buys you: the high-bit UB disappears — `bits_*` shift `1ULL`, not `1`, and
> work on `u64`. Precondition: `bit < 64`. Note these return `u64`; assign
> back into a `u64`/`usize` flags word.

</details>

<details>
<summary><b>2 — Shift count and hand-rolled rotation</b></summary>

```c
/* RAW — variable shift >= width is UB; and the classic rotate idiom is UB
   when shift == 0, because `x >> (64 - 0)` shifts by the full width. */
u64 r = (x << s) | (x >> (64 - s));  /* UB if s == 0, or s >= 64 */
```
```c
/* SAFE — rotation that masks the count and special-cases 0 */
u64 r = bits_rotl(x, s);             /* left-rotate; shift auto-masked to 0..63 */
u64 l = bits_rotr(x, s);             /* right-rotate */
```
> Buys you: no shift-width UB. `bits_rotl` / `bits_rotr` mask the shift to
> `0..63` and handle `shift == 0` correctly. They always rotate the full 64
> bits — for a narrow (e.g. 8-bit) rotation, use the worked formula in the
> `bits.h` docblock rather than masking the result, which can let high bits
> bleed in.

</details>

<details>
<summary><b>3 — Count leading/trailing zeros, popcount</b></summary>

```c
/* RAW — the compiler builtins are UB for a zero input on many platforms,
   and hand-rolled bit-counting is easy to get subtly wrong. */
u32 lz = __builtin_clzll(value);     /* UB when value == 0 */
```
```c
/* SAFE — defined for every input, including zero */
u32 lz = bits_clz(value);            /* leading zeros; returns 64 if value == 0 */
u32 tz = bits_ctz(value);            /* trailing zeros; returns 64 if value == 0 */
u32 n  = bits_popcount(value);       /* set-bit count, 0..64 */
```
> Buys you: a defined answer for `value == 0` (the raw builtins are UB there),
> and tested popcount / clz / ctz that compile to a single instruction where
> the hardware has it and fall back to portable C otherwise. Related:
> `bits_ffs` / `bits_fls` (1-indexed first/last set bit, 0 if none),
> `bits_is_power_of_two`, `bits_next_power_of_two`.

</details>

<details>
<summary><b>4 — CRC: a standard checksum, named exactly</b></summary>

```c
/* RAW — a CRC loop or table copied in, named by its polynomial alone:
   "CRC-16/CCITT" is 0x1021 for at least two different CRCs (initial value,
   bit order), so the other end computes another one and every frame fails. */
u16 crc = 0xFFFF;
for (usize i = 0; i < len; i++) { /* … 0x1021, but which variant? … */ }
```
```c
/* SAFE — the variant by its CRC-catalogue name; its check value, the CRC
   of "123456789", is in the header and tested. */
#include "util/crc.h"
u16 c = crc16_ibm_3740(frame, len);   /* "CCITT-FALSE": 0x29B1 */
u16 k = crc16_kermit(frame, len);     /* "CCITT" (KERMIT): 0x2189 */
u32 z = crc32_iso_hdlc(data, n);      /* the CRC-32 of zlib and Ethernet */
z = crc32_iso_hdlc_update(z, more, m); /* the same CRC, continued */
```
> Buys you: thirteen standard CRCs (AUTOSAR's seven: `crc8_sae_j1850`,
> `crc8_autosar`, `crc16_ibm_3740`, `crc16_arc`, `crc32_iso_hdlc`,
> `crc32_autosar`, `crc64_xz`; and `crc7_mmc`, `crc8_smbus`,
> `crc16_xmodem`, `crc16_kermit`, `crc16_modbus`, `crc32_iscsi`), each a
> one-shot function and an `_update` that continues it over data in pieces,
> each tested against its published check value (VERIFY-317). Computed bit
> by bit with no table: small, slower on large buffers. Not cryptographic.
> Precondition: `data` may be `NULL` only when `len` is 0.

</details>

<details>
<summary><b>5 — A set of flags in an array of words</b></summary>

```c
/* RAW — word and bit worked out at each use, no index checked, 1 << 31 not
   defined for an int, and the words never cleared */
u32 used[8];                           /* 256 flags */
used[i / 32] |= 1 << (i % 32);
```
```c
/* SAFE — a bitset: the words, and how many flags they hold */
#include "data/bitset.h"
u64 words[BITSET_WORD_COUNT(256)];
Bitset used;
bitset_init(&used, words, 256u);       /* every flag clear */
bitset_set(&used, i);                  /* i >= 256 is a contract violation */
if (bitset_test(&used, i)) { use(bitset_count(&used)); }

/* each flag that is set, from the lowest */
for (option_usize at = bitset_find_first_option(&used);
     option_usize_is_some(at);
     at = bitset_find_next_option(&used, option_usize_unwrap(at))) {
    use(option_usize_unwrap(at));
}
```
> Buys you: an index past the end stopped, not a word beyond the array
> changed, and the counting and searching done 64 flags at a time.

</details>

<details>
<summary><b>6 — The order of the bits turned round</b></summary>

```c
/* RAW — 1 << 31 not defined for an int, and a loop of 32 for 64 bits */
u64 r = 0;
for (int i = 0; i < 32; i++) { if (v & (1 << i)) { r |= 1 << (31 - i); } }
```
```c
/* SAFE — bit 0 becomes bit 63, and so on, from bits_test and bits_set */
static u64 reverse(u64 v) {
    u64 r = 0u;
    for (u32 i = 0u; i < 64u; i++) {
        if (bits_test(v, i)) { r = bits_set(r, 63u - i); }
    }
    return r;
}
```
> Buys you: no shift that C leaves undefined. For the lowest `n` bits alone,
> shift the result right by `64 - n`. Not `bits_bswap64`, which turns the
> order of the bytes and leaves the bits of each as they are. A loop of 64
> steps: where it runs millions of times a second, use a table or the
> processor's own instruction.

</details>

<details>
<summary><b>7 — A varint: a number in as few bytes as it needs</b></summary>

```c
/* RAW — reads past the end of a message cut short, and shifts by more
   than the type has where one goes on too long */
do { b = *p++; v |= (b & 0x7F) << s; s += 7; } while (b & 0x80);
```
```c
/* SAFE — seven bits a byte, the lowest first, as Protocol Buffers and
   LEB128 have them: nothing read past len, and no value above a u32 */
static usize varint_put(u8 out[5], u32 v) {
    usize n = 0u;
    while (v >= 0x80u) { out[n++] = (u8)((v & 0x7Fu) | 0x80u); v >>= 7; }
    out[n++] = (u8)v;
    return n;
}
/* the bytes read, or 0 if the input is cut short or too large */
static usize varint_get(const u8* in, usize len, u32* v) {
    u64 r = 0u;
    for (usize n = 0u; (n < len) && (n < 5u); n++) {
        r = bits_insert(r, in[n], (u32)n * 7u, 7u);
        if (!bits_test(in[n], 7u)) {
            if (r > UINT32_MAX) { return 0u; }
            *v = (u32)r;
            return n + 1u;
        }
    }
    return 0u;
}
```
> Buys you: a message cut short, one that goes on too long and one too large
> for a `u32` each give 0, and leave `*v` as it was.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-compare"></a>
## `Comparison (< > <= >= == !=)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `compare.h` (`algo_cmp_i32`, `algo_cmp_f64`, … and the `algo_cmp_fn`
> / `algo_pred_fn` typedefs). Pulls in `types.h`, so:
> ```c
> #include "core/primitives/compare.h"
> ```

**Plain comparison of two values is fine as-is.** `if (a < b)` on integers
needs no Canon-C form — there is nothing unsafe about it. This entry is about
the case that *does* go wrong: writing a **comparator** for sorting, searching,
or an ordered container. Two classic comparator bugs have safe replacements
here.

<details>
<summary><b>1 — Don't subtract to compare</b></summary>

```c
/* RAW — the "clever" comparator. a - b overflows for extreme values,
   which is UB for signed and gives a wrong sign for unsigned. */
int cmp(const void* a, const void* b) {
    return *(const i32*)a - *(const i32*)b;   /* overflows; wrong order */
}
```
```c
/* SAFE — use the built-in comparator, or the same branchless pattern */
/* built-in: */
algo_cmp_fn cmp = algo_cmp_i32;        /* correct for the full i32 range */

/* or, if you must hand-write one, the safe shape is: */
int my_cmp(const void* a, const void* b, void* ctx) {
    (void)ctx;
    i32 x = *(const i32*)a, y = *(const i32*)b;
    return (x > y) - (x < y);          /* always -1, 0, or +1; never overflows */
}
```
> Buys you: a correct ordering across the whole value range. The `a - b` trick
> overflows (UB for signed) and inverts for values far apart; the
> `(x > y) - (x < y)` pattern the `algo_cmp_*` functions use is always exactly
> -1/0/+1. Built-ins exist for every primitive width: `algo_cmp_u8` …
> `algo_cmp_u64`, `algo_cmp_i8` … `algo_cmp_i64`, `algo_cmp_usize` /
> `algo_cmp_isize`, each with an `_desc` descending variant.
>
> **Migrating from `qsort`?** Canon-C's comparator takes a **third** argument,
> `void* ctx` (the `algo_cmp_fn` signature), where the standard `qsort`
> comparator takes only two. The `ctx` is an optional caller context, may be
> NULL, and is simply `(void)ctx;`-ignored by every built-in. To adapt an
> existing two-arg comparator, add the third parameter and ignore it — the body
> is otherwise unchanged.
>
> Verification scope: the contract of each `algo_cmp_*` says what it returns,
> below 0 exactly where `*a` comes before `*b`, above 0 exactly where `*b` comes
> before `*a`, and with that 0 where neither does; of `f32` and `f64` too, where
> a NaN comes after every number. WP proves it, and that each is a total order
> (VERIFY-005, VERIFY-084, VERIFY-362). A comparator of your own is inside the
> proofs of the sorts, the searches and the priority queue if it writes nothing
> and its answers are those of an order.

</details>

<details>
<summary><b>2 — Floating-point comparison with NaN</b></summary>

```c
/* RAW — raw < on floats is not a total order: every comparison with NaN is
   false, so a NaN in the data breaks sorting (intransitive, undefined order). */
int cmp(const void* a, const void* b) {
    f64 x = *(const f64*)a, y = *(const f64*)b;
    return (x < y) ? -1 : (x > y) ? 1 : 0;   /* NaN compares equal to all → broken */
}
```
```c
/* SAFE — built-in float comparator imposes a total order (NaN sorts last) */
algo_cmp_fn cmp = algo_cmp_f64;        /* f32 variant: algo_cmp_f32 */
```
> Buys you: a usable total order in the presence of NaN. With raw `<`, a NaN
> element makes every comparison against it false, so a sort can't place it and
> the result is undefined. `algo_cmp_f32` / `algo_cmp_f64` define a total order
> by sorting all NaNs to one end (last in ascending, and two NaNs compare
> equal); the `_desc` variants reverse the numeric order and move NaN to the
> front. If your float data can never contain NaN this doesn't bite — but a
> built-in costs nothing and removes the assumption.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-logical"></a>
## `Logical (&& || !)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `ptr.h` (`ptr_is_valid`), so:
> ```c
> #include "core/primitives/ptr.h"
> ```

A condition that is not a `bool` (`if (count)`, `if (!ptr)`) is
[`if` / `else`](#c-if)'s case 2.

<details>
<summary><b>1 — A side effect on the right of && or ||</b></summary>

```c
/* RAW — when ready is false, log_attempt() is never called: the right
   operand runs only sometimes */
if (ready && log_attempt()) { send(); }
```
```c
/* SAFE — what must always run, in a statement of its own */
bool logged = log_attempt();
if (ready && logged) { send(); }
```
> Buys you: an effect that happens whatever the left operand is. MISRA
> C:2012 rule 13.5 forbids persistent side effects on the right of `&&`
> and `||`.

</details>

<details>
<summary><b>2 — & where && was meant</b></summary>

```c
/* RAW — & evaluates both sides: p->ok is read even when p is NULL */
if ((p != NULL) & p->ok) { use(p); }
```
```c
/* SAFE — && stops at the first false, so p->ok is read only for a valid p */
if (ptr_is_valid(p) && p->ok) { use(p); }
```
> Buys you: the second test guarded by the first. `ptr_is_valid(p)` is
> `p != NULL`, named.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-ternary"></a>
## `Ternary (?:)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`require_msg`), which pulls in `types.h`
> (`CANON_I32_MAX`), so:
> ```c
> #include "core/primitives/contract.h"
> ```

A `MIN` or `MAX` macro built on `?:` is [`Arithmetic`](#c-arith)'s case 3.

```c
/* RAW — the branches meet at a common type: with step a u32, -step is a
   u32 too, 5 becomes 4294967291, and its conversion to i32 is the
   implementation's */
i32 delta = up ? (i32)step : -step;
```
```c
/* SAFE — convert once, checked; then both branches are i32 */
require_msg(step <= (u32)CANON_I32_MAX, "delta: step too large");
i32 s = (i32)step;
i32 delta = up ? s : -s;
```
> Buys you: both branches of one type, so no conversion hides between
> them. Nest no `?:` in another, and give neither branch a side effect:
> an `if` says it plainer.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-sizeof"></a>
## `sizeof` / `_Alignof`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `memory.h` (`mem_alloc_type`, `mem_alloc_array`), so:
> ```c
> #include "core/memory.h"
> ```

`sizeof` on an array parameter is [`Array`](#c-array)'s case 1; `_Alignof`,
C11's, is `ALIGN_OF` in `ptr.h` ([`Pointer definition`](#c-ptr), case 3).

```c
/* RAW — sizeof(p) is the pointer's size, 8 bytes on a 64-bit target, not
   the Item's; and n * sizeof(Item) can wrap */
Item* p = malloc(sizeof(p));
Item* many = malloc(n * sizeof(Item));
```
```c
/* SAFE — the allocator takes the type, and does the arithmetic */
Item* p = mem_alloc_type(Item);              /* sizeof(Item) bytes, or NULL */
Item* many = mem_alloc_array(Item, n);       /* n * sizeof(Item), checked, or NULL */
```
> Buys you: a size that is the type's, and a multiplication that cannot
> wrap: `mem_alloc_array` returns `NULL` when it would. Where you write
> `sizeof` yourself, write `sizeof *p`, which follows `p`'s type.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-cast"></a>
## `Cast`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `compare.h` (`algo_cmp_fn`), which pulls in `types.h`, so:
> ```c
> #include "core/primitives/compare.h"
> ```

Three casts have entries of their own: narrowing a value
([`Variable definition`](#c-var), case 3), a pointer to a more aligned type
([`Pointer definition`](#c-ptr), case 3), and casting `const` away
([`const` / `volatile`](#c-qualifiers), case 2). Two more:

<details>
<summary><b>1 — A function pointer cast to another signature</b></summary>

```c
/* RAW — calling a function through a pointer of another type is undefined
   behavior, however alike the parameters look */
int compare_ages(const Person* a, const Person* b);
algo_cmp_fn cmp = (algo_cmp_fn)compare_ages;
```
```c
/* SAFE — an adapter with the pointer's exact signature, its casts inside */
int compare_ages_cmp(const void* a, const void* b, void* ctx) {
    (void)ctx;
    return compare_ages((const Person*)a, (const Person*)b);
}
algo_cmp_fn cmp = compare_ages_cmp;    /* no cast: the compiler checks the type */
```
> Buys you: a call the language defines; the adapter costs nothing once
> inlined. GCC's `-Wcast-function-type`, in `-Wextra`, reports the RAW
> cast.

</details>

<details>
<summary><b>2 — A pointer kept in an integer</b></summary>

```c
/* RAW — a u32 holds half of a 64-bit pointer: the address is lost */
u32 handle = (u32)ptr;
```
```c
/* SAFE — uintptr_t holds any object pointer, and gives it back */
uintptr_t handle = (uintptr_t)(void*)ptr;
void* back = (void*)handle;            /* the same pointer */
```
> Buys you: the whole address, on every width. On CHERI, `uintptr_t` holds
> the capability as well (`docs/implementation-defined.md`).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-addrderef"></a>
## `Address-of & dereference (& *)`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `ownership.h` (`borrowed`, `CANON_DROP_IF`), `memory.h`
> (`mem_free`), so:
> ```c
> #include "core/ownership.h"
> #include "core/memory.h"
> ```

Dereferencing a pointer that may be `NULL` is
[`Pointer definition`](#c-ptr)'s case 2. Two more:

<details>
<summary><b>1 — The address of a local, returned</b></summary>

```c
/* RAW — buf ends when the function returns: the caller gets a dangling
   pointer */
const char* format_id(u32 id) {
    char buf[16];
    /* ... write id into buf ... */
    return buf;
}
```
```c
/* SAFE — the caller owns the storage and lends it */
bool format_id(u32 id, borrowed(char*) out, usize out_size) {
    require_msg(out != NULL, "format_id: out is NULL");
    if (out_size < 11u) { return false; }      /* 10 digits and '\0' */
    /* ... write id into out ... */
    return true;
}
```
> Buys you: storage that lives as long as its caller needs. GCC's
> `-Wreturn-local-addr`, on by default, reports the RAW return.

</details>

<details>
<summary><b>2 — A pointer used after its memory is freed</b></summary>

```c
/* RAW — after free, p still holds the address, and a later use is
   undefined; it often works, until it does not */
free(p);
/* ... */
if (p != NULL) { p->count++; }
```
```c
/* SAFE — free and forget in one step: p is NULL after */
CANON_DROP_IF(p, mem_free);
/* ... */
if (p != NULL) { p->count++; }         /* now true only while p is owned */
```
> Buys you: a test that means what it says. Other pointers to the same
> memory are not cleared: keep one owner (see
> [`struct`](#c-struct), case 2).

</details>

<details>
<summary><b>3 — A view kept longer than what it looks at</b></summary>

```c
/* RAW — title points into the buffer, which is then used for another text:
   the title changes without a word */
const char* title = stringbuf_str(&sb);
stringbuf_init_buffer(&sb, buf, sizeof buf);
draw(title);
```
```c
/* SAFE — a view that knows its source */
#include "semantics/borrow.h"
#include "data/stringbuf.h"
borrowed_str title = stringbuf_as_borrowed_str(&sb);
draw(borrowed_str_get(&title));
stringbuf_close(&sb);                  /* from here on the buffer is free */
/* borrowed_str_get(&title) here: a contract violation, where the build
   checks lifetimes */
```
> Buys you: a read of a dead view stopped where it happens, in a build
> with CMake's `-DCANON_LIFETIME=debug` (`CANON_LIFETIME_DEBUG`; its
> tokens are `lifetime.h`'s). Any other build does not check, and the
> view is then the pointer and its length, with its source beside them.
> `bitset.h` gives such a view of its words too.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-member"></a>
## `Member access (. ->)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `dynvec.h` (`DEFINE_DYNVEC`), so:
> ```c
> #include "data/convenience/dynvec.h"
> ```

`p->field` with `p` possibly `NULL` is [`Pointer definition`](#c-ptr)'s
case 2; a union's member other than the last written,
[`union`](#c-union)'s case 1. One more:

```c
/* RAW — a push may move the buffer to a larger one: first then points into
   freed memory */
Sample* first = dynvec_Sample_first(&samples);
dynvec_Sample_push(&samples, s);
use(first->value);
```
```c
/* SAFE — keep the index, not the pointer, and read after the push */
if (!dynvec_Sample_push(&samples, s)) {
    return;                            /* out of memory */
}
Sample first;
if (dynvec_Sample_get(&samples, 0, &first)) {
    use(first.value);
}
```
> Buys you: a position that survives growth. Canon-C's `vec` (a fixed
> capacity, in the caller's buffer) keeps its buffer; `dynvec` and `smallvec` may
> move theirs, at any push, insert, reserve or shrink. An insert or a remove moves
> the elements behind it, in each of them.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-subscript"></a>
## `Subscript ([])`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `slice.h` (`bytes_from`, `bytes_at`, `DEFINE_SLICE`). Pulls in
> `types.h` and `contract.h`, so:
> ```c
> #include "core/slice.h"
> ```

Raw `arr[i]` does no bounds checking — `i >= len` reads or writes out of
bounds, which is undefined behavior and the root of most memory-corruption
bugs. A *slice* carries its length alongside the pointer, so access can be
checked against it.

<details>
<summary><b>1 — Byte buffer access</b></summary>

```c
/* RAW — no bound check; buf[i] with i >= len is out-of-bounds UB */
u8 b = buf[i];
buf[i] = 0;
```
```c
/* SAFE — wrap the buffer as a slice; access through bytes_at (NULL on OOB) */
bytes_t view = bytes_from(buf, len);
u8* p = bytes_at(view, i);       /* NULL if view.ptr is NULL or i >= len */
if (p) {
    u8 b = *p;
    *p = 0;
}
```
> Buys you: an out-of-bounds index returns `NULL` instead of corrupting
> memory. `bytes_at(b, i)` (slice.h) is NULL-safe and bounds-checked. Note it
> returns a **raw pointer, not an `Option`** — `slice.h` lives in `core/` and
> by design does not depend on `semantics/`, so the result is checked with a
> plain `if (p)`. `bytes_from`/`bytes_at` and the slicing helpers
> (`bytes_slice`, `bytes_take`, `bytes_skip`) are WP-verified. A view that is
> only read, `cbytes_t`, has the same by the same names (`cbytes_at`,
> `cbytes_slice`, …), and `cbytes_at` gives a `const u8*`.

</details>

<details>
<summary><b>2 — Typed element access</b></summary>

```c
/* RAW — a typed array indexed with no bounds awareness */
i32 v = arr[i];
```
```c
/* SAFE — a typed slice with bounds-checked access */
DEFINE_SLICE(i32)                       /* once, at file scope */

slice_i32 s = slice_i32_from(arr, len);

i32 v;
if (!slice_i32_get(s, i, &v)) {         /* false if i >= len (copies element) */
    return ERROR_INDEX;
}
/* or, for a pointer instead of a copy: */
i32* p = slice_i32_at(s, i);            /* NULL if out of bounds */
```
> Buys you: bounds-checked typed access without carrying a separate length
> parameter. `slice_T_get(s, i, &out)` copies the element and returns `false`
> on out-of-bounds; `slice_T_at(s, i)` returns a pointer or `NULL`.
> `DEFINE_SLICE(T)` is invoked once per element type at file scope to generate
> the `slice_T` family.
>
> Verification note: the `DEFINE_SLICE`-generated functions carry their
> contracts in the macro body. They are proved when the unit is preprocessed
> with `-CC` (VERIFY-025: the `-CC` workflow proves them at `i32`, and
> `frama-c-array` at `int`); under Frama-C's default `-C` the contracts are
> stripped before expansion (VERIFY-007). The `bytes_t` / `cbytes_t` / `str_t`
> functions in case 1 are proved under either.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-if"></a>
## `if` / `else`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`unreachable_msg`), which pulls in `types.h`, so:
> ```c
> #include "core/primitives/contract.h"
> ```

<details>
<summary><b>1 — A branch without braces</b></summary>

```c
/* RAW — the second line looks guarded, and runs every time */
if (len > max)
    len = max;
    truncated = true;
```
```c
/* SAFE — braces on every branch, one line or many */
if (len > max) {
    len = max;
    truncated = true;
}
```
> Buys you: a branch whose extent is its braces. GCC's
> `-Wmisleading-indentation`, in `-Wall`, reports the RAW form; MISRA
> C:2012 rule 15.6.

</details>

<details>
<summary><b>2 — A condition that is not a bool</b></summary>

```c
/* RAW — what is tested is left to the reader */
if (count) { /* ... */ }
if (!ptr) { /* ... */ }
if (flags & MASK) { /* ... */ }
```
```c
/* SAFE — each condition a comparison, its intent written */
if (count != 0u) { /* ... */ }
if (ptr == NULL) { /* ... */ }
if ((flags & MASK) != 0u) { /* ... */ }
```
> Buys you: conditions a reader and a checker take as written (MISRA
> C:2012 rule 14.4). For bits, `bits_test` ([`Bitwise`](#c-bitwise)) says
> it in one call.

</details>

<details>
<summary><b>3 — An else-if chain with no final else</b></summary>

```c
/* RAW — any other mode does nothing, and says nothing */
if (mode == MODE_A) { run_a(); }
else if (mode == MODE_B) { run_b(); }
```
```c
/* SAFE — a final else: what cannot happen is said so, or handled */
if (mode == MODE_A) {
    run_a();
} else if (mode == MODE_B) {
    run_b();
} else {
    unreachable_msg("mode is neither A nor B");
}
```
> Buys you: the case nobody listed, caught (MISRA C:2012 rule 15.7). Where
> the value comes from outside the program, the final `else` returns an
> error instead.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-switch"></a>
## `switch` / `case` / `default`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`unreachable_msg`), so:
> ```c
> #include "core/primitives/contract.h"
> ```

A `default` for a value that cannot occur is [`assert`](#c-assert)'s
case 3, `unreachable_msg`.

```c
/* RAW — no break: CMD_START runs on into CMD_STOP's code */
switch (cmd) {
    case CMD_START: start();
    case CMD_STOP:  stop(); break;
    default: break;
}
```
```c
/* SAFE — each case ends in break or return, and the default says what it means */
switch (cmd) {
    case CMD_START:
        start();
        break;
    case CMD_STOP:
        stop();
        break;
    default:
        unreachable_msg("unknown command");
}
```
> Buys you: each case does what it shows. GCC's `-Wimplicit-fallthrough`,
> in `-Wextra`, reports the RAW case; MISRA C:2012 rules 16.3 and 16.4.
> Where the value comes from outside the program, the `default` returns
> an error instead.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-for"></a>
## `for`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `find.h` (`algo_find`), so:
> ```c
> #include "algo/find/find.h"
> ```

A signed index against an unsigned length is
[`Integer types & widths`](#c-widths)' case 3; counting an unsigned index
down, [`Increment / decrement`](#c-incdec)'s case 3.

<details>
<summary><b>1 — One element too many</b></summary>

```c
/* RAW — <= runs to len itself, one past the end */
for (usize i = 0; i <= len; i++) { sum += buf[i]; }
```
```c
/* SAFE — < against the length, the counter changed only by the loop */
for (usize i = 0; i < len; i++) {
    sum += buf[i];
}
```
> Buys you: indices 0 to `len - 1` and no more. Where the loop walks an
> array, a slice keeps `len` with the pointer ([`Array`](#c-array), case
> 1). MISRA C:2012 rule 14.2: change the counter in the third clause only.

</details>

<details>
<summary><b>2 — A floating-point counter</b></summary>

```c
/* RAW — 0.1 is not exact in binary: x never equals 1.0, and != never stops */
for (f64 x = 0.0; x != 1.0; x += 0.1) { use(x); }
```
```c
/* SAFE — count with an integer; compute the float from it */
for (u32 i = 0; i < 10u; i++) {
    f64 x = (f64)i * 0.1;
    use(x);
}
```
> Buys you: exactly ten iterations (MISRA C:2012 rule 14.1).

</details>

<details>
<summary><b>3 — A search written by hand</b></summary>

```c
/* RAW — the bounds and the "not found" written again at each search */
int idx = -1;
for (int i = 0; i < n; i++) {
    if (vals[i] < 0) { idx = i; break; }
}
```
```c
/* SAFE — the library's search: bounds checked once, "not found" a false */
static bool is_negative(const void* elem, void* ctx) {
    (void)ctx;
    return *(const i32*)elem < 0;
}

usize idx = 0;
const void* hit = NULL;
bool found = algo_find(vals, n, sizeof vals[0], is_negative, NULL, &idx, &hit);
```
> Buys you: a loop written, tested and proved once, not again at each use.
> Cases 4 to 7 show the others of `algo/`; `sort` and `search` are
> [`Function pointers`](#c-fn-ptr)' cases 3 and 4.

</details>

<details>
<summary><b>4 — An array filled from another</b></summary>

```c
/* RAW — nothing says that volts has room for n */
for (usize i = 0; i < n; i++) {
    volts[i] = (f32)raw[i] * 0.0048828125f;
}
```
```c
/* SAFE — map: one function for one element, both lengths compared first */
#include "algo/map/map.h"
DEFINE_SLICE(u16)                      /* once each, at file scope */
DEFINE_SLICE(f32)
DEFINE_ALGO_MAP(u16, f32)
static void to_volts(f32* out, const u16* in, void* ctx) {
    (void)ctx;
    *out = (f32)*in * 0.0048828125f;
}

algo_map_slice_u16_f32(volts, raw, to_volts, NULL);
```
> Buys you: an output that is too short is a contract violation before the
> first write. `DEFINE_ALGO_MAP_INPLACE(T)` changes the elements where
> they are.

</details>

<details>
<summary><b>5 — The elements that pass a test, copied out</b></summary>

```c
/* RAW — as many are written as pass, whatever the size of high */
usize kept = 0;
for (usize i = 0; i < n; i++) {
    if (vals[i] > limit) { high[kept++] = vals[i]; }
}
```
```c
/* SAFE — filter: writes no more than the output holds, says how many */
#include "algo/filter/filter.h"
DEFINE_SLICE(i32)                      /* once each, at file scope */
DEFINE_ALGO_FILTER(i32)
static bool above(const void* elem, void* ctx) {
    return *(const i32*)elem > *(const i32*)ctx;
}

i32 high[64];
usize kept = algo_filter_slice_i32(high, 64u, vals, above, &limit);
```
> Buys you: no write past `high`. When it is full, filter stops: `kept`
> equal to 64 may mean there were more. An output as long as the input
> always suffices, and may be the input itself.

</details>

<details>
<summary><b>6 — One answer from all the elements</b></summary>

```c
/* RAW — a sum in the elements' own type, which overflows, and a flag that
   one loop sets and the next forgets to clear */
i32 total = 0;
bool found = false;
for (usize i = 0; i < n; i++) { total += vals[i]; }
for (usize i = 0; i < n; i++) { if (vals[i] < 0) { found = true; } }
```
```c
/* SAFE — fold makes one value of them; any and all ask one question */
#include "algo/fold/fold.h"
#include "algo/any_all/any_all.h"
DEFINE_SLICE(i32)                      /* once each, at file scope */
DEFINE_ALGO_FOLD(i32)
DEFINE_ALGO_ANY_ALL(i32)
static void add(void* total, const i32* elem, void* ctx) {
    (void)ctx;
    *(i64*)total += *elem;
}
static bool is_negative(const void* elem, void* ctx) {
    (void)ctx;
    return *(const i32*)elem < 0;
}

i64 total = 0;
algo_fold_slice_i32(&total, vals, add, NULL);
bool any_negative = algo_any_slice_i32(vals, is_negative, NULL);
```
> Buys you: a total of the type you choose, here one that four billion
> elements cannot overflow, and `any` stops at the first hit.
> `algo_fold_result_slice_i32` is a fold that can fail: it stops at the
> first error and returns it.

</details>

<details>
<summary><b>7 — Reversing an array, or dropping its repeats</b></summary>

```c
/* RAW — i < n where i < n / 2 was meant: each pair is swapped twice, and
   nothing has changed */
for (usize i = 0; i < n; i++) {
    i32 t = vals[i]; vals[i] = vals[n - 1u - i]; vals[n - 1u - i] = t;
}
```
```c
/* SAFE — both work in place */
#include "algo/reverse/reverse.h"
#include "algo/unique/unique.h"
DEFINE_SLICE(i32)                      /* once each, at file scope */
DEFINE_ALGO_REVERSE(i32)
DEFINE_ALGO_UNIQUE(i32)

usize left = algo_unique_slice_i32(vals, algo_cmp_i32, NULL);
algo_reverse_slice_i32(slice_i32_from(vals.ptr, left));
```
> Buys you: loops already tested and proved. `unique` drops an element equal to the
> one before it: sort first
> ([`Function pointers`](#c-fn-ptr)' case 3) to drop every repeat. It
> returns how many are left, at the front.

</details>

<details>
<summary><b>8 — Counting by steps</b></summary>

```c
/* RAW — after 250 the next is 260, which a u8 holds as 4: the loop never
   ends */
for (u8 i = 0; i < 255; i += 10) { use(i); }
```
```c
/* SAFE — a range: where it starts, where it stops, its step */
#include "data/range.h"
range steps = range_make(0, 255, 10);
while (range_has_next(&steps)) {
    use((u8)range_next(&steps));       /* 0, 10, ... 250 */
}
```
> Buys you: a count that cannot pass its end, up or down
> (`range_make(250, -1, -10)`). `RANGE_FOR(i, range_make(0, 255, 10))` is
> the same in one line; without GNU C's or C23's `typeof` its variable is
> an `isize` you declare (`range.h`).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-while"></a>
## `while`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

<details>
<summary><b>1 — A wait with no bound</b></summary>

```c
/* RAW — if the device never answers, this never ends */
while (!device_ready()) { }
```
```c
/* SAFE — a bound on the loop: the wait ends, and says whether it succeeded */
enum { READY_TRIES = 1000 };
bool ready = false;
for (u32 tries = 0; tries < READY_TRIES && !ready; tries++) {
    ready = device_ready();
}
if (!ready) { /* timed out: report it */ }
```
> Buys you: a loop with an upper bound (the Power of Ten's rule 2), and a
> failure the program sees. On an RTOS, wait on the kernel's event with a
> timeout instead of polling.

</details>

<details>
<summary><b>2 — A semicolon for a body</b></summary>

```c
/* RAW — the ; is the loop's body: the block below runs once, after it */
while (next_job(&jobs, &job));
{
    handle(job);
}
```
```c
/* SAFE — the braces right after the condition, the body inside them */
while (next_job(&jobs, &job)) {
    handle(job);
}
```
> Buys you: the body you meant. Clang's `-Wempty-body` reports the RAW
> form.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-do"></a>
## `do` / `while`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

```c
/* RAW — the body runs before the test: with count == 0 it still reads
   items[0] */
usize i = 0;
do {
    use(items[i]);
    i++;
} while (i < count);
```
```c
/* SAFE — test first wherever zero iterations can happen */
for (usize i = 0; i < count; i++) {
    use(items[i]);
}
```
> Buys you: no iteration for no items. `do` / `while` has one common safe
> use, the body of a macro of several statements
> ([`#define` macros](#c-define), case 3).

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-breakcont"></a>
## `break` / `continue`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

<details>
<summary><b>1 — continue past the step</b></summary>

```c
/* RAW — continue goes back to the test and skips i++: at the first
   skipped item the loop never ends */
usize i = 0;
while (i < n) {
    if (skip(i)) { continue; }
    use(i);
    i++;
}
```
```c
/* SAFE — a for loop: continue goes through the i++ */
for (usize i = 0; i < n; i++) {
    if (skip(i)) { continue; }
    use(i);
}
```
> Buys you: a step taken on every path.

</details>

<details>
<summary><b>2 — break inside a switch inside a loop</b></summary>

```c
/* RAW — this break leaves the switch, not the loop, which goes on */
for (usize i = 0; i < n; i++) {
    switch (cmds[i]) {
        case CMD_STOP: break;          /* meant: stop the loop */
        default: run(cmds[i]); break;
    }
}
```
```c
/* SAFE — a flag the loop's condition reads: the exit in one place */
bool stop = false;
for (usize i = 0; i < n && !stop; i++) {
    switch (cmds[i]) {
        case CMD_STOP:
            stop = true;
            break;
        default:
            run(cmds[i]);
            break;
    }
}
```
> Buys you: the loop ends where its condition says (MISRA C:2012 rule
> 15.4, one exit from a loop). A function that returns from inside the
> loop says it as plainly.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-goto"></a>
## `goto` / labels

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `scope.h` (`DEFER`), `arena.h` (`arena_mark`, `arena_reset_to`).
> `scope.h` has no dependencies; `arena.h` pulls in `contract.h` for
> `require_msg`:
> ```c
> #include "core/scope.h"
> #include "core/arena.h"
> ```

Cleanup scattered across every exit path is easy to get wrong — miss one
release and you leak, double one and you corrupt. There are two safe shapes,
and which one you use depends on whether the block can exit early.

> Concurrency: an arena is shared mutable state. `arena_mark` / `arena_alloc` /
> `arena_reset_to` on the same arena from two tasks will race — give each task
> its own arena, or guard the arena with a mutex. The proofs assume one owner.

<details>
<summary><b>1 — Run-to-completion block → DEFER</b></summary>

```c
/* RAW — cleanup written manually at the end; easy to forget as the body grows,
   and skipped entirely if someone adds an early return later */
ArenaMark mark = arena_mark(&scratch);
void* tmp = arena_alloc(&scratch, 1024);
compute_with(tmp);
arena_reset_to(&scratch, mark);
```
```c
/* SAFE — DEFER pairs cleanup with acquisition; fires at the closing brace */
ArenaMark mark = arena_mark(&scratch);
DEFER(arena_reset_to(&scratch, mark)) {
    void* tmp = arena_alloc(&scratch, 1024);
    compute_with(tmp);
}   /* arena reset to `mark` here */
```
> Buys you: cleanup is lexically tied to acquisition and runs at the end of the
> block. `DEFER` (scope.h) is pure C99 and compiles to the same code as writing
> the cleanup by hand — zero runtime cost.
>
> **Critical limit:** `DEFER` fires on normal fall-through and `continue`, but
> **NOT** on `return`, `break`, or an outward `goto`. If the body can exit early
> on an error path, the cleanup is silently skipped — use case 2 instead. Reserve
> `DEFER` for blocks that run to completion, or for advisory cleanup (logging,
> timing) where a skipped run is harmless. Never use it for security-critical
> wipes.

</details>

<details>
<summary><b>2 — Error-return paths → single goto cleanup</b></summary>

```c
/* RAW — cleanup duplicated on every exit; miss one and you leak */
int load(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return -1;
    void* buf = malloc(4096);
    if (!buf) { fclose(f); return -1; }
    if (read_into(f, buf) < 0) { free(buf); fclose(f); return -1; }
    use(buf);
    free(buf); fclose(f);
    return 0;
}
```
```c
/* SAFE — every exit routes through one cleanup block, reverse-order release */
int load(const char* path) {
    require_msg(path != NULL, "load: path is NULL");

    int   rc  = 0;
    FILE* f   = NULL;
    void* buf = NULL;

    f = fopen(path, "r");
    if (!f) { rc = -1; goto done; }

    buf = malloc(4096);
    if (!buf) { rc = -1; goto done; }

    if (read_into(f, buf) < 0) { rc = -1; goto done; }
    use(buf);

done:
    if (buf) free(buf);     /* reverse acquisition order */
    if (f)   fclose(f);
    return rc;
}
```
> Buys you: one cleanup block every path routes through; adding an error path
> later is a single `goto done;` line. This is the portable shape — it works on
> MSVC (unlike `__attribute__((cleanup))`) and is proven at scale in the Linux
> kernel and glibc. Use this, **not** `DEFER`, whenever the function returns
> early after acquiring a resource. The `if (buf)` / `if (f)` guards make the
> label safe to reach before everything is acquired.
>
> For sensitive data (keys, passwords), wipe with `mem_secure_zero` (see
> [`memcpy` / `memmove` / `memset` / `memcmp`](#c-mem)) *before* the free in the
> cleanup block — and never rely on `DEFER` for that wipe, since an early
> return would skip it.

</details>

<details>
<summary><b>3 — Cleanups that depend on how far the work came</b></summary>

```c
/* RAW — a flag for each step, set by hand and tested at the end; the one
   forgotten leaves the bus locked */
bool locked = false;
if (shared) { bus_lock(bus); locked = true; }
sensor_power(sensor, true);
/* ... work, with memory from scratch ... */
sensor_power(sensor, false);
if (locked) { bus_unlock(bus); }
arena_reset(scratch);
```
```c
/* SAFE — a region: each step says how it is undone; the end undoes them,
   the last first, then resets the arena */
#include "core/region.h"
static void undo_lock(void* ctx)  { bus_unlock(ctx); }
static void undo_power(void* ctx) { sensor_power(ctx, false); }

Region job;
region_begin(&job);
region_attach_arena(&job, scratch);
if (shared) {
    if (!region_register(&job, undo_lock, bus)) { region_end(&job); return false; }
    bus_lock(bus);
}
if (!region_register(&job, undo_power, sensor)) { region_end(&job); return false; }
sensor_power(sensor, true);
/* ... work, with memory from scratch ... */
region_end(&job);
return true;
```
> Buys you: only what was done is undone, in the right order, by one call.
> Say how a step is undone first, then do it: `region_register` returns
> `false` when its table is full (`REGION_MAX_CLEANUP`, 8 by default). An
> early `return` must still pass `region_end`.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-setjmp"></a>
## `setjmp` / `longjmp`

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form. This entry is guidance, not a wrapper. Its SAFE form
> returns a Result (`result.h`), its error an `Error` (`error.h`), the
> type made once in your own header, `CANON_RESULT(int, Error)`, as the
> README's Usage makes its own:
> ```c
> #include "semantics/error.h"
> #include "semantics/result/result.h"
> ```

`setjmp`/`longjmp` perform a non-local jump: `longjmp` unwinds the stack back to
a saved `setjmp` point, skipping every intervening function's normal exit. That
is precisely the control flow Canon-C's cleanup discipline is built to make
visible and provable — so the two are fundamentally at odds.

```c
/* RAW — longjmp skips every cleanup between here and the setjmp.
   Any DEFER, any goto-cleanup, any free in an unwound frame is bypassed. */
if (setjmp(env) == 0) {
    void* buf = malloc(4096);
    risky();                 /* if this longjmps, buf leaks — cleanup is skipped */
    free(buf);
} else {
    /* jumped back here; buf is unreachable and leaked */
}
```
```c
/* SAFE — model the error as a value and return it through the normal path */
result_int_Error r = risky_checked();  /* returns an error instead of jumping */
if (result_int_Error_is_err(r)) {
    /* handle; every cleanup on the way out still runs */
    return r;              /* or: TRY(int, Error, risky_checked()); */
}
```
> Why no wrapper: there is nothing to wrap — the hazard is the mechanism itself.
> `longjmp` defeats `DEFER` (which doesn't fire on non-local exit), defeats the
> `goto cleanup` shape (the label is jumped over), and leaves any
> partially-constructed object in an indeterminate state with no diagnostic.
> Local objects modified between `setjmp` and `longjmp` and not declared
> `volatile` are also undefined after the jump. The Canon-C model is the
> opposite discipline: **errors are values**, propagated through `Result`/`Option`
> on the normal return path, where every cleanup runs and the verifier can follow
> the flow. (For functions with no payload — the classic returns-0-or-−1
> shape — there is no unit `Result` type; return the `Error` enum itself and
> test it with `error_is_ok`.) If you have inherited code built on
> `setjmp`/`longjmp`, isolate it,
> confine the jump to a single leaf scope that owns no resources, and convert the
> boundary to a `Result` as soon as you can — and note that MISRA C:2012
> (Rule 21.4) prohibits `<setjmp.h>` outright, which is the same conclusion from
> the certification side.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-return"></a>
## `return`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `option.h` (`CANON_OPTION`), `result.h` (`CANON_RESULT`), its
> error an `Error` (`error.h`), and `ownership.h` (`borrowed`), so:
> ```c
> #include "core/ownership.h"
> #include "semantics/error.h"
> #include "semantics/option/option.h"
> #include "semantics/result/result.h"
> ```

Each Option and Result type is made once, in a header of your own
([`typedef`](#c-typedef), case 2). An early `return` that leaves a resource
unreleased is [`goto` / labels](#c-goto)'.

<details>
<summary><b>1 — "Not found" mixed into the values</b></summary>

```c
/* RAW — -1 means "no reading", and -1 is also a reading: the caller
   cannot tell them apart */
i32 last_reading(const i32* readings, usize n);
```
```c
/* SAFE — absence a value of its own type */
CANON_OPTION(i32)                      /* once, in your own header */

option_i32 last_reading(borrowed(const i32*) readings, usize n) {
    if (readings == NULL || n == 0u) {
        return option_i32_none();
    }
    return option_i32_some(readings[n - 1u]);
}
```
> Buys you: a caller that must ask, `option_i32_is_some(r)`, before
> `option_i32_unwrap(r)`; an unwrap of none is a contract violation, not a
> garbage value.

</details>

<details>
<summary><b>2 — An error code beside an out-parameter</b></summary>

```c
/* RAW — on failure *out keeps whatever it held, and a caller that ignores
   the int reads it anyway */
int port_from(u32 raw, u16* out);
```
```c
/* SAFE — the value or a named error, never both */
CANON_RESULT(u16, Error)               /* once, in your own header */

result_u16_Error port_from(u32 raw) {
    if (raw == 0u || raw > 65535u) {
        return result_u16_Error_err(ERR_OUT_OF_RANGE);
    }
    return result_u16_Error_ok((u16)raw);
}
```
> Buys you: an error the caller reads, `result_u16_Error_get_err(r, &e)`,
> and `error_message(e)` to print it; inside a function that returns the
> same Result, `TRY(u16, Error, port_from(raw));` passes an error up in
> one line. The README's Usage builds one end to end.

</details>

<details>
<summary><b>3 — An error that does not say where it came from</b></summary>

```c
/* RAW — three calls down the port was wrong; all that is left to print is
   "failed" */
if (load_config(raw, &cfg) != 0) { fprintf(stderr, "failed\n"); }
```
```c
/* SAFE — each level adds its line; the caller prints them all */
#include "semantics/diag.h"
bool read_port(u32 raw, u16* port, Diag* diag) {
    if (raw == 0u || raw > 65535u) {
        DIAG_PUSH(diag, ERR_OUT_OF_RANGE, "the port is not in 1 to 65535");
        return false;
    }
    *port = (u16)raw;
    return true;
}
bool load_config(u32 raw, Config* cfg, Diag* diag) {
    if (!read_port(raw, &cfg->port, diag)) {
        DIAG_PUSH(diag, ERR_PARSE_FAILED, "the configuration was not loaded");
        return false;
    }
    return true;
}

Diag diag = diag_init();
if (!load_config(raw, &cfg, &diag)) { diag_print(&diag, stderr); }
```
> Buys you: the first cause and each step up from it, with its file and
> line, and no heap: a `Diag` holds 8 lines (`DIAG_MAX_FRAMES`), and keeps the
> first cause and the newest where there are more.
> `diag_render` writes the text into a buffer, where there is no `stderr`.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-fn-def"></a>
## `Function definition`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

Checking the arguments at the top is [`assert`](#c-assert)'s case 1; a
function a header defines is `static inline`
([`Storage classes`](#c-storage), case 1).

<details>
<summary><b>1 — An empty parameter list</b></summary>

```c
/* RAW — before C23, () declares a function whose arguments nothing checks:
   reset(1, 2, 3) compiles */
int reset();
```
```c
/* SAFE — (void) says there are none, and the compiler holds each call to it */
int reset(void);
```
> Buys you: calls checked against the prototype. `-Wstrict-prototypes`
> reports the RAW form; MISRA C:2012 rule 8.2.

</details>

<details>
<summary><b>2 — A function called before it is declared</b></summary>

```c
/* RAW — no declaration in sight: C89 assumed int compute(), and C99
   forbids the call */
i32 caller(void) { return compute(3); }
```
```c
/* SAFE — a prototype before the first call: in the header for other files,
   at the top of the file for a static one */
static i32 compute(i32 x);

i32 caller(void) { return compute(3); }

static i32 compute(i32 x) { return x / 2; }
```
> Buys you: each call checked against the definition's types.
> `-Wimplicit-function-declaration`, an error in Canon-C's builds, reports
> the RAW call.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-fn-params"></a>
## `Function parameters`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `slice.h` (`cbytes_t`, `cbytes_from`), so:
> ```c
> #include "core/slice.h"
> ```

An out-parameter that may be `NULL` is better a return value
([`return`](#c-return), case 2).

<details>
<summary><b>1 — A pointer and its length as two parameters</b></summary>

```c
/* RAW — nothing ties n to buf: a caller can pass another buffer's length */
u32 sum_bytes(const u8* buf, usize n);
u32 s = sum_bytes(header, sizeof payload);   /* compiles */
```
```c
/* SAFE — one parameter: the bytes and their count together */
u32 sum_bytes(cbytes_t data) {
    u32 s = 0;
    for (usize i = 0; i < data.len; i++) {
        s += data.ptr[i];
    }
    return s;
}
/* the caller: sum_bytes(cbytes_from(header, sizeof header)) */
```
> Buys you: the length made with its pointer, where the buffer is known.
> `cbytes_from` refuses a `NULL` with a non-zero length, and `cbytes_take`,
> `cbytes_skip` and `cbytes_slice` cut a view without leaving it; `bytes_t` is
> the writable view, `slice_T` the typed one ([`Array`](#c-array), case 1).

</details>

<details>
<summary><b>2 — A parameter changed in the body</b></summary>

```c
/* RAW — len changes half-way: the code below the change reads another len
   than the caller passed */
void clear_body(u8* buf, usize len) {
    len -= 2;                          /* and wraps when len < 2 */
    for (usize i = 0; i < len; i++) { buf[i + 1] = 0; }
}
```
```c
/* SAFE — parameters read-only; what changes gets a local and a name */
void clear_body(u8* buf, const usize len) {
    const usize body = (len > 2u) ? len - 2u : 0u;
    for (usize i = 0; i < body; i++) { buf[i + 1u] = 0u; }
}
```
> Buys you: a parameter that means one thing throughout (MISRA C:2012 rule
> 17.8), and the wrap at `len < 2` handled where it shows.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-fn-return"></a>
## `Return value`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `str.h` (`cstr_copy_into`), so:
> ```c
> #include "util/str/str.h"
> ```

The value and its error together is [`return`](#c-return)'s case 2.

<details>
<summary><b>1 — A result ignored</b></summary>

```c
/* RAW — the copy may not have happened, and name is then what it was */
cstr_copy_into(name, sizeof name, input);
use(name);
```
```c
/* SAFE — each result that can report a failure is tested */
if (!cstr_copy_into(name, sizeof name, input)) {
    return false;                      /* too long */
}
use(name);
return true;
```
> Buys you: no path past a failure (MISRA C:2012 rule 17.7). Canon-C's
> functions report failure in what they return (a `bool`, a `NULL`, a
> Result); none is marked so that the compiler insists, so the test is
> the caller's to write.

</details>

<details>
<summary><b>2 — A pointer to a static buffer</b></summary>

```c
/* RAW — one buffer for every call: the next call overwrites this one's
   result, and two threads overwrite each other's */
const char* level_name(u32 level) {
    static char buf[16];
    /* ... */
    return buf;
}
```
```c
/* SAFE — the caller's buffer, and its size */
bool level_name(u32 level, char* out, usize out_size) {
    const char* name = (level == 0u) ? "debug" : "info";
    return cstr_copy_into(out, out_size, name);
}
```
> Buys you: a result that belongs to its call: reentrant, and safe from
> two threads at once.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-fn-ptr"></a>
## `Function pointers`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `compare.h` (`algo_cmp_fn`), `contract.h` (`require_msg`), so:
> ```c
> #include "core/primitives/compare.h"
> #include "core/primitives/contract.h"
> ```

A cast to another signature is [`Cast`](#c-cast)'s case 1.

<details>
<summary><b>1 — A call through a pointer that may be NULL</b></summary>

```c
/* RAW — never registered, handler is NULL: the call jumps to address 0 */
handler(event);
```
```c
/* SAFE — a missing callback is a contract violation, caught before the call */
require_msg(handler != NULL, "dispatch: no handler registered");
handler(event);
```
> Buys you: a report with its file and line, not a jump to nowhere.

</details>

<details>
<summary><b>2 — A callback's state in a global</b></summary>

```c
/* RAW — the comparator reads a global: one sort at a time, and none from
   an interrupt */
static i32 g_pivot;
int by_distance(const void* a, const void* b);
```
```c
/* SAFE — the state travels in the context pointer Canon-C's callbacks take */
int by_distance(const void* a, const void* b, void* ctx) {
    const i64 pivot = *(const i32*)ctx;
    i64 da = (i64)*(const i32*)a - pivot;
    i64 db = (i64)*(const i32*)b - pivot;
    if (da < 0) { da = -da; }
    if (db < 0) { db = -db; }
    return (da > db) - (da < db);
}
algo_cmp_fn cmp = by_distance;         /* its type checked, no cast */
```
> Buys you: as many sorts at once as there are contexts. The differences
> are taken in `i64`, so no `i32` overflows.

</details>

<details>
<summary><b>3 — qsort</b></summary>

```c
/* RAW — the difference overflows: -2000000000 may come after 2000000000,
   and equal elements may change places */
int compare(const void* a, const void* b) {
    return *(const int*)a - *(const int*)b;
}
qsort(vals, n, sizeof vals[0], compare);
```
```c
/* SAFE — sort.h, with compare.h's comparator for the type */
#include "algo/sort/sort.h"
DEFINE_SLICE(i32)                      /* once each, at file scope */
DEFINE_ALGO_SORT(i32)

i32 temp[64];
algo_sort_slice_i32(vals, algo_cmp_i32, NULL, temp, 64u);   /* temp: as long as vals */
```
> Buys you: equal elements stay in their order, on every system the same,
> no heap, and a context for a comparator that needs one. A slice longer
> than `temp` is sorted without it, and slower.

</details>

<details>
<summary><b>4 — bsearch</b></summary>

```c
/* RAW — a pointer or NULL: where the key would go, bsearch does not say */
int* hit = bsearch(&key, vals, n, sizeof vals[0], compare);
```
```c
/* SAFE — search.h: the slice is sorted by the same comparator */
#include "algo/search/search.h"
DEFINE_SLICE(i32)                      /* once each, at file scope */
DEFINE_ALGO_SEARCH(i32)

option_usize hit = algo_find_sorted_slice_i32(vals, &key, algo_cmp_i32, NULL);
if (option_usize_is_some(hit)) { use(option_usize_unwrap(hit)); }
usize place = algo_lower_bound_slice_i32(vals, &key, algo_cmp_i32, NULL);
```
> Buys you: the index of the first match, or none, and with
> `lower_bound` the place that keeps the order. `algo_is_sorted_slice_i32`
> (`sort.h`) says whether the slice is sorted at all.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-variadic"></a>
## `Variadic functions`

[↑ Back to constructs](#table-of-c-constructs)

> No Canon-C form but the log's (case 3, `log_macros.h`): cases 1 and 2 are
> guidance, not a wrapper. The forms use `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

A variadic function receives no type and no count for its arguments
beyond what it is told; MISRA C:2012 rule 17.1 forbids `<stdarg.h>`.

<details>
<summary><b>1 — A format that does not match its argument</b></summary>

```c
/* RAW — %d takes an int and %u an unsigned: a u64 or a usize passed to
   them is undefined behavior, and prints garbage on 32-bit targets */
printf("%d of %u\n", count, total);    /* count: u64, total: usize */
```
```c
/* SAFE (no Canon-C form) — each width's own format macro, and %zu for usize */
#include <inttypes.h>
#include <stdio.h>
printf("%" PRIu64 " of %zu\n", count, total);
```
> Buys you: a format that matches on every target. `-Wformat`, in `-Wall`,
> checks `printf`'s, and that of each of Canon-C's functions that take one,
> `log_fmt` (`LOG_INFO_FMT` and the rest) and `stringbuf_append_fmt` among
> them, which tell GCC and Clang so. `LOG_INFO(msg)` takes one string, and
> nothing to match.

</details>

<details>
<summary><b>2 — A variadic function of your own</b></summary>

```c
/* RAW — the callee trusts count and each type: a wrong call reads garbage */
i64 sum(usize count, ...);
```
```c
/* SAFE (no Canon-C form) — the values in an array, their count beside them */
i64 sum(const i32* values, usize count) {
    i64 total = 0;
    for (usize i = 0; values != NULL && i < count; i++) {
        total += values[i];
    }
    return total;
}
/* the caller: const i32 v[] = { 1, 2, 3 }; sum(v, 3); */
```
> Buys you: arguments of a type the compiler checks.

</details>

<details>
<summary><b>3 — printf for a log</b></summary>

```c
/* RAW — nothing says how bad it is, errors go where the results go, and a
   line that could not be written is lost without a word */
printf("disk %s: %u%% full\n", name, percent);
```
```c
/* SAFE — a level on each line; errors on stderr */
#include "util/log/log_macros.h"
LOG_WARN_FMT("disk %s: %u%% full", name, percent);

result_bool_Error r = log_fmt(LOG_LEVEL_ERROR, "disk %s is full", name);
if (result_bool_Error_is_err(r)) { /* the line was not written */ }
```
> Buys you: `[WARN]` or `[ERROR]` before each line, its end added, and, by
> `log.h`'s `log_fmt`, whether it was written. GCC and Clang check the format
> against its arguments (case 1); `LOG_WARN(msg)` takes a text that needs
> none.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-heap"></a>
## `malloc` / `calloc` / `realloc` / `free`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `memory.h` (`mem_alloc`, `mem_free`, `mem_alloc_array`,
> `mem_alloc_type`), `arena.h` (`arena_alloc`, `arena_alloc_array`). Both pull
> in the substrate they need:
> ```c
> #include "core/memory.h"
> #include "core/arena.h"
> ```

Raw `malloc` has two recurring hazards: the array-size multiply (`count *
size`) can overflow `usize`, so you allocate too little and then write past the
buffer — the classic integer-overflow-to-heap-overflow bug — and the matching
`free` is easy to miss, double, or skip on an early return.

> Concurrency: an arena is single-owner by design (see the note in
> [`goto` / labels](#c-goto)). `mem_alloc`/`mem_free` inherit the thread-safety
> of the underlying allocator — on bare metal with no locked allocator, treat
> them as unguarded and confine or mutex accordingly.

<details>
<summary><b>1 — Array allocation → mem_alloc_array (overflow-checked)</b></summary>

```c
/* RAW — count * sizeof(Item) can overflow usize, under-allocating; the
   subsequent writes then overflow the heap buffer. */
Item* arr = malloc(count * sizeof(Item));
```
```c
/* SAFE — the size multiply goes through checked_mul; overflow → NULL */
Item* arr = mem_alloc_array(Item, count);   /* NULL on overflow OR alloc failure */
if (!arr) return ERROR_ALLOC;
/* ... */
mem_free(arr);                              /* NULL-safe */
```
> Buys you: the `count * size` overflow is detected and returns `NULL` instead
> of silently under-allocating. `mem_alloc_array(Type, count)` (memory.h)
> routes through `mem_alloc_array_checked`, which uses `checked_mul`. For a
> single object use `mem_alloc_type(Type)`; for raw bytes, `mem_alloc(size)`.
> Free anything from these with `mem_free` (NULL-safe; do not `free()` it with
> libc, and do not `mem_free` arena/pool memory).

</details>

<details>
<summary><b>2 — Scoped allocation → arena (no per-object free)</b></summary>

```c
/* RAW — heap allocation with a matching free you must not forget or double,
   on every exit path */
Item* arr = malloc(count * sizeof(Item));
/* ... use ...; each early return must free(arr) exactly once */
free(arr);
```
```c
/* SAFE — allocate from an arena; release everything at once, no per-object free */
Item* arr = arena_alloc_array(&scratch, Item, count);   /* NULL if it doesn't fit */
if (!arr) return ERROR_ALLOC;
/* ... use ...; no free — arena_reset(&scratch) (or a mark rollback) frees all */
```
> Buys you: no per-allocation `free`, so no leak-on-early-return and no
> double-free. `arena_alloc_array(arena, Type, count)` (arena.h) bump-allocates
> from a caller-owned buffer; the whole arena is released by `arena_reset` or a
> mark rollback (see the `DEFER` + `arena_mark` pattern in
> [`goto` / labels](#c-goto)). Prefer this for temporary, scoped allocations.
> The tradeoff is the point of an arena: there is **no** individual free.
>
> Overflow: `arena_alloc_array` and `arena_alloc_array_zero` guard the
> `sizeof(Type) * (count)` multiply and return `NULL` on overflow with the
> arena untouched — the same contract as `mem_alloc_array`. Macro caveat:
> `count` is evaluated twice, so bind side-effecting expressions to a
> variable first (the `checked_min`/`checked_max` rule). For *manual* size
> computations feeding raw `arena_alloc`, still compute the byte count with
> `checked_mul` first.

</details>

<details>
<summary><b>3 — An array that grows by realloc</b></summary>

```c
/* RAW — realloc's result over the only pointer to the block: when it fails
   the block is lost, and the next line writes through NULL */
if (n == cap) {
    cap *= 2u;
    arr = realloc(arr, cap * sizeof arr[0]);
}
arr[n++] = item;
```
```c
/* SAFE — a list that grows */
#include "data/convenience/dynvec.h"
DEFINE_DYNVEC(Item)                    /* once, at file scope: dynvec_Item */

dynvec_Item list = dynvec_Item_init();
if (!dynvec_Item_push(&list, item)) { /* no memory: the list is as it was */ }
/* ... */
dynvec_Item_free(&list);
```
> Buys you: the size's multiplication checked, and a failure that keeps
> what you have. A pointer to an element holds until the next push, which
> may move them all. `smallvec.h` keeps the first few elements in the
> object and takes the heap only past them; where there is no heap,
> `vec.h` ([`Array`](#c-array), case 4).

</details>

<details>
<summary><b>4 — Many objects of one size</b></summary>

```c
/* RAW — a malloc for each node: any of them can fail, in the middle of the
   work, and each must be freed */
Node* node = malloc(sizeof *node);
node->value = 1;                       /* and NULL was not tested */
```
```c
/* SAFE — a pool: room for all of them taken once, at the start */
#include "core/pool.h"
Pool nodes;
if (!pool_init_type(&nodes, arena, Node, 128u)) { return false; }
Node* node = pool_alloc_type_zero(&nodes, Node);   /* NULL when 128 are in use */
if (node == NULL) { return false; }
node->value = 1;
/* ... */
pool_reset(&nodes);                    /* all 128 are free again */
```
> Buys you: memory that runs out at the start or not at all, and every
> object reached by its index (`pool_get_type(&nodes, i, Node)`). Objects
> are not freed one by one: where they must be, in any order, a pool is not
> the form.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-mem"></a>
## `memcpy` / `memmove` / `memset` / `memcmp`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `memory.h` (`mem_copy`, `mem_move`, `mem_zero`, `mem_set`,
> `mem_secure_zero`, `mem_equal`, `mem_compare`). So:
> ```c
> #include "core/memory.h"
> ```

The raw `mem*` functions are undefined behavior on `NULL`, have no bounds
awareness, and `memcpy` on overlapping regions is undefined. The Canon-C
wrappers are NULL-safe and zero-size-safe, and the copy variant actively
rejects overlap.

<details>
<summary><b>1 — Copy → mem_copy / mem_move</b></summary>

```c
/* RAW — UB if dest or src is NULL; memcpy on overlapping regions is undefined */
memcpy(dest, src, n);
```
```c
/* SAFE — NULL-safe; mem_copy rejects overlap, mem_move handles it */
mem_copy(dest, src, n);   /* no-op if either is NULL or n == 0; requires no overlap */
mem_move(dest, src, n);   /* use this when the regions may overlap */
```
> Buys you: `NULL`/zero-size become no-ops instead of UB, and `mem_copy`
> (memory.h) fires a contract violation if the two regions overlap — pointing
> you at `mem_move`, which handles overlap correctly. Reaching for `memcpy`
> when you needed `memmove` is a real and silent bug; `mem_copy` catches it.

</details>

<details>
<summary><b>2 — Zero / set → mem_zero / mem_set (and secure)</b></summary>

```c
/* RAW — fine until ptr is NULL; and the compiler may DELETE a final
   memset(key, 0, n) it considers dead, leaving secrets in memory */
memset(buf, 0, n);
memset(key, 0, sizeof(key));   /* may be optimized away! */
```
```c
/* SAFE — NULL-safe; the secure variant cannot be optimized away */
mem_zero(buf, n);                  /* NULL / zero-size safe */
mem_set(buf, value, n);
mem_secure_zero(key, sizeof(key)); /* survives dead-store elimination — for secrets */
```
> Buys you: NULL-safe zero/set, plus `mem_secure_zero` (memory.h) for wiping
> keys, passwords, and sensitive buffers. An ordinary `memset` whose result is
> never read again is allowed to be removed by the optimizer, silently leaving
> secrets in RAM; `mem_secure_zero` is written to survive that.

</details>

<details>
<summary><b>3 — Compare → mem_equal / mem_compare</b></summary>

```c
/* RAW — UB on NULL; and memcmp is not constant-time (a timing side channel) */
if (memcmp(a, b, n) == 0) { /* ... */ }
```
```c
/* SAFE — NULL-safe equality / ordering */
if (mem_equal(a, b, n)) { /* ... */ }   /* both NULL → true; one NULL → false */
int c = mem_compare(a, b, n);            /* memcmp-style ordering, NULL-safe */
```
> Buys you: defined NULL behavior (both-NULL equal, one-NULL unequal) and
> zero-size handled. One caveat is unchanged from the raw form: neither is
> constant-time — do **not** use `mem_equal` / `mem_compare` to compare
> cryptographic secrets, exactly as you would not use raw `memcmp` for that.
>
> Type-safe macros remove the `sizeof` boilerplate for same-type objects:
> `mem_zero_type(ptr)`, `mem_copy_type(dest, src)`, `mem_equal_type(a, b)`.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-str"></a>
## `String functions (strcpy, strlen, ...)`

[↑ Back to constructs](#table-of-c-constructs)

> Headers: `str.h` (`cstr_concat_into`, `cstr_equal`, `cstr_len`),
> `str_split.h` (`str_split`), `parse.h` (`parse_i64`), so:
> ```c
> #include "util/str/str.h"
> #include "util/str/str_split.h"
> #include "util/parse.h"
> ```

Copying into a fixed buffer, `strcpy`'s case, is
[`String literal` / `char[]`](#c-strlit)'s case 3, `cstr_copy_into`.

<details>
<summary><b>1 — strcat</b></summary>

```c
/* RAW — strcpy and strcat write past path when dir and name are long */
strcpy(path, dir);
strcat(path, name);
```
```c
/* SAFE — all or nothing, the buffer's size given once */
char path[64] = "";
if (!cstr_concat_into(path, sizeof path, dir, name)) {
    /* too long: path unchanged */
}
```
> Buys you: no write past the buffer, and no half-built path. To append, as
> `strcat` does, give the buffer as the first string too:
> `cstr_concat_into(path, sizeof path, path, ".cfg")`.

</details>

<details>
<summary><b>2 — strcmp and strlen on a NULL</b></summary>

```c
/* RAW — strcmp and strlen on a NULL pointer are undefined behavior */
if (strcmp(user, "root") == 0) { /* ... */ }
usize n = strlen(user);
```
```c
/* SAFE — NULL-safe by design: a NULL equals only a NULL, and its length is 0 */
if (cstr_equal(user, "root")) { /* ... */ }
usize n = cstr_len(user);
```
> Buys you: a missing string handled as one, not as a crash. Where `NULL`
> means a bug instead, say so with `require_msg` first
> ([`Pointer definition`](#c-ptr), case 2).

</details>

<details>
<summary><b>3 — atoi</b></summary>

```c
/* RAW — atoi returns 0 for "0", for "abc" and for "", and its overflow is
   undefined behavior */
int port = atoi(arg);
```
```c
/* SAFE — the number, or why not: "" and "abc" are ERR_PARSE_FAILED, a number
   too large ERR_OVERFLOW */
const char* end = NULL;
i64 value = 0;
result_i64_Error r = parse_i64(arg, &end);
if (!result_i64_Error_get_ok(r, &value) || *end != '\0') {
    /* not a whole number */
}
```
> Buys you: a failure told from a zero. `parse_i64` reads a prefix and
> sets `end` after it; testing `*end` refuses "12abc". It reads decimal, as
> `atoi` does, "010" being ten, and hex after `0x`. `parse_u64` refuses a
> minus sign, and `parse_f64` and `parse_f32` read a `double` and a `float` the
> same way. For a narrower integer, read it with one of the first two, compare it
> with its range, and then convert it: `parse.h` shows how.

</details>

<details>
<summary><b>4 — strtok</b></summary>

```c
/* RAW — strtok writes '\0' into line and keeps its place in a static: it
   destroys its input and is not reentrant */
char* field = strtok(line, ",");
```
```c
/* SAFE — split without changing the string: each part a pointer and a length */
str_t parts[8];
result_usize_Error r = str_split(str_from_cstr(line), ',', parts, 8u);
if (result_usize_Error_is_err(r)) {
    /* more than 8 parts */
}
```
> Buys you: the input unchanged, no hidden state, and a line with more parts
> than room for them told apart. `str_trim_whitespace` trims a part, and
> `str_to_cstr` copies one out as a C string (`str_view.h`);
> `str_split_keep_empty` keeps the empty parts between two commas.

</details>

<details>
<summary><b>5 — A text built piece by piece</b></summary>

```c
/* RAW — snprintf returns the length it wanted: once a piece does not fit, n
   passes the end, sizeof line - n wraps, and the next piece is written
   outside */
usize n = 0;
n += (usize)snprintf(line + n, sizeof line - n, "id=%u", id);
n += (usize)snprintf(line + n, sizeof line - n, " name=%s", name);
```
```c
/* SAFE — a buffer that knows how full it is */
#include "data/stringbuf.h"
char line[64];
StringBuf sb;
stringbuf_init_buffer(&sb, line, sizeof line);
bool whole = stringbuf_append_fmt(&sb, "id=%u", id)
          && stringbuf_append(&sb, " name=")
          && stringbuf_append(&sb, name);
/* line is a terminated string either way; whole says if nothing is missing */
```
> Buys you: a piece that does not fit is left out whole, and you are told.
> The buffer may come from an arena (`stringbuf_init_arena`). A text whose
> length nobody can bound grows on the heap: `dynstring.h`, the same
> calls, and `dynstring_free` at the end.

</details>

<details>
<summary><b>6 — Joining strings with a separator</b></summary>

```c
/* RAW — a separator after the last one, too, and no end to out */
for (usize i = 0; i < n; i++) {
    strcat(out, parts[i]);
    strcat(out, ", ");
}
```
```c
/* SAFE */
#include "util/str/str_join.h"
char out[80];
if (!cstr_join(out, sizeof out, parts, n, ", ")) { /* too long: out is "" */ }
```
> Buys you: the separator between, never after, and all of the text or
> none. `str_join` joins `str_t` views, `str_split`'s parts for one.

</details>

<details>
<summary><b>7 — The same names, compared again and again</b></summary>

```c
/* RAW — every record has a copy of its name, and every comparison reads
   both to the end */
if (strcmp(a->name, b->name) == 0) { match(a, b); }
```
```c
/* SAFE — each name kept once; equal names are one pointer */
#include "util/str/intern.h"
InternPool names;
if (!intern_pool_init(&names, arena, 256u)) { return false; }
result_str_t_Error first = intern_string(&names, str_from_cstr(a));
result_str_t_Error second = intern_string(&names, str_from_cstr(b));
if (result_str_t_Error_is_err(first) || result_str_t_Error_is_err(second)) {
    return false;                      /* 256 names, or the arena full */
}
bool same = intern_equals(result_str_t_Error_unwrap(first),
                          result_str_t_Error_unwrap(second));
```
> Buys you: a comparison of two pointers, once the names are in the pool.
> They live as long as the arena.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-file"></a>
## `Files (fopen, fread, fwrite, ...)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `file.h` (`file_read_all_arena`, `file_write_all_atomic`), so:
> ```c
> #include "util/file.h"
> ```

It needs `<stdio.h>`'s files: on a board without them there is nothing to
read or write.

<details>
<summary><b>1 — Reading a whole file</b></summary>

```c
/* RAW — the size by fseek and ftell, which C does not promise to count a
   file's bytes so, and not one call tested */
FILE* f = fopen(path, "r");
fseek(f, 0, SEEK_END);
long n = ftell(f);
rewind(f);
char* text = malloc((size_t)n + 1);
fread(text, 1, (size_t)n, f);
```
```c
/* SAFE — the text with its length, or why there is none */
result_str_t_Error r = file_read_all_arena(path, arena);
if (result_str_t_Error_is_err(r)) {
    Error why = result_str_t_Error_unwrap_err(r);
    use_message(error_message(why));   /* not found, no permission, too long ... */
    return false;
}
str_t text = result_str_t_Error_unwrap(r);
```
> Buys you: one call, the file closed on every path, and an error with a
> name. A `'\0'` follows the text, which lives as long as the arena.

</details>

<details>
<summary><b>2 — Writing a file over the old one</b></summary>

```c
/* RAW — "w" empties the file first: a full disk or a crash leaves neither
   the old settings nor the new; and only fclose may say so */
FILE* f = fopen(path, "w");
fputs(settings, f);
fclose(f);
```
```c
/* SAFE — written beside the file, then put in its place */
result_usize_Error r = file_write_all_atomic(path, str_from_cstr(settings));
if (result_usize_Error_is_err(r)) { return false; }   /* the old file is as it was */
```
> Buys you: the old file or the new one, on a POSIX system even while
> another program reads it. After a power failure the new one may be
> missing: nothing is forced to the disk. `file_write_all` writes in place.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-define"></a>
## `#define` macros

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

<details>
<summary><b>1 — A function-like macro</b></summary>

```c
/* RAW — a macro evaluates an argument as often as it names it:
   SQUARE(i++) increments i twice, undefined behavior */
#define SQUARE(x) ((x) * (x))
```
```c
/* SAFE — a static inline function: each argument evaluated once, its type checked */
static inline u64 square_u32(u32 x) {
    return (u64)x * (u64)x;            /* no u32 product to overflow */
}
```
> Buys you: a call that behaves as one (MISRA C:2012 directive 4.9).
> Canon-C's own headers are functions, and macros only where C needs one:
> a type's generator, `require_msg`'s file and line.

</details>

<details>
<summary><b>2 — A macro without parentheses</b></summary>

```c
/* RAW — DOUBLE(a + b) expands to a + b * 2 */
#define DOUBLE(x) x * 2
```
```c
/* SAFE — each parameter, and the whole, in parentheses */
#define DOUBLE(x) ((x) * 2)

u32 d = DOUBLE(a + b);                 /* ((a + b) * 2) */
```
> Buys you: the expression the call reads as (MISRA C:2012 rule 20.7).

</details>

<details>
<summary><b>3 — A macro of several statements</b></summary>

```c
/* RAW — after an if without braces, only the first statement is guarded */
#define SWAP_U32(a, b) u32 t = (a); (a) = (b); (b) = t
```
```c
/* SAFE — do { ... } while (0): several statements, one statement */
#define SWAP_U32(a, b) do { u32 swap_tmp_ = (a); (a) = (b); (b) = swap_tmp_; } while (0)

if (lo > hi) {
    SWAP_U32(lo, hi);
}
```
> Buys you: a macro that acts as one statement wherever a statement goes.
> Canon-C's `TRY` and `CANON_DROP` are written so.

</details>

<details>
<summary><b>4 — A constant</b></summary>

```c
/* RAW — no type, and no name left once the preprocessor has run */
#define BUF_SIZE 64
```
```c
/* SAFE — a named constant the compiler and the debugger know */
enum { BUF_SIZE = 64 };
static const u32 TIMEOUT_MS = 250u;
```
> Buys you: a constant with a type and a scope. An `enum` constant is an
> `int`, usable as an array's size; a `static const` has the type you give
> it.

</details>

<details>
<summary><b>5 — A size in kilobytes</b></summary>

```c
/* RAW — 40 * 1024 is computed in int: on a 16-bit target it overflows */
#define LOG_BYTES (40 * 1024)
static u8 log_store[LOG_BYTES];
```
```c
/* SAFE — computed in usize */
#include "core/primitives/sizes.h"
#define LOG_BYTES (40u * CANON_KB)
static u8 log_store[LOG_BYTES];
```
> Buys you: a size of the type sizes have. `CANON_MB` and `CANON_GB` are
> beside it, with the alignment that suits any type
> (`CANON_DEFAULT_ALIGN`).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-include"></a>
## `#include`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, so:
> ```c
> #include "core/primitives/types.h"
> ```

<details>
<summary><b>1 — A header without a guard</b></summary>

```c
/* RAW — included twice, its typedef is defined twice: in C99, an error */
typedef struct Sensor { u32 id; } Sensor;
```
```c
/* SAFE — a guard named after the file's path, as each of Canon-C's headers has */
#ifndef APP_SENSORS_H
#define APP_SENSORS_H
typedef struct Sensor { u32 id; } Sensor;
#endif
```
> Buys you: a header any file may include, as often as it does. Canon-C's
> guards are `CANON_` and the path (`CANON_UTIL_CRC_H`), so yours, under
> your own prefix, cannot meet one.

</details>

<details>
<summary><b>2 — What another header happens to include</b></summary>

```c
/* RAW — uses bool and printf, and includes neither: it builds only while
   another header includes them */
#include "core/arena.h"
```
```c
/* SAFE — include what you use, each Canon-C header by its path from the
   repository's root */
#include <stdbool.h>
#include <stdio.h>
#include "core/arena.h"
```
> Buys you: a file that builds when another header changes what it
> includes. Build with `-I path/to/Canon-C` and include `"core/memory.h"`,
> not `"memory.h"`: three of Canon-C's headers share a name with a
> platform's (`memory.h`, `error.h`, `search.h`), and the path keeps them
> apart (VERIFY-143).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-ifdef"></a>
## `Conditional compilation (#if / #ifdef)`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `types.h`, which includes `<stdint.h>`, so:
> ```c
> #include "core/primitives/types.h"
> ```

<details>
<summary><b>1 — An undefined name in #if</b></summary>

```c
/* RAW — an undefined name in #if is 0, without a word: a misspelt option
   turns its feature off */
#if ENABLE_TRACNG
#endif
```
```c
/* SAFE — ask whether it is defined */
#if defined(ENABLE_TRACING)
#define TRACE_ON 1
#else
#define TRACE_ON 0
#endif
```
> Buys you: a test of what you named. `-Wundef` reports the RAW form;
> MISRA C:2012 rule 20.9.

</details>

<details>
<summary><b>2 — A configuration the code does not handle</b></summary>

```c
/* RAW — on any other target the fast path is gone, and nothing says so */
#if defined(__x86_64__)
    /* the fast path */
#endif
```
```c
/* SAFE — a configuration the code cannot serve stops the build, with a reason */
#if !defined(UINT64_MAX)
#error "this module needs 64-bit integers"
#endif
```
> Buys you: a build that fails where it would be wrong. Canon-C's headers
> do the same: `types.h` without the exact-width integers, `compare.h`
> under finite math.

</details>

Canon-C's own options (`NDEBUG`, `CANON_NO_REQUIRE`, `CANON_STRICT`,
`CANON_FREESTANDING`, `CANON_LIFETIME_DEBUG`, `CANON_ALLOW_FINITE_MATH`)
are the build's, set on the compiler's command line: a `#define` before one
file's `#include` sets it for that file alone, and every other file's copy
of the same header behaves as before. Code turned off with `#if 0` is
better deleted: version control keeps it.

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-assert"></a>
## `assert`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`require` / `require_msg`, `ensure` / `ensure_msg`,
> `canon_unreachable` / `unreachable_msg`, `panic`). Pulls in `types.h`, so:
> ```c
> #include "core/primitives/contract.h"
> ```

Plain `assert` is one tool for several different jobs, and it vanishes entirely
under `NDEBUG`. Canon-C splits it by *intent*: a check on the caller's input, a
check on your own logic, an impossible path, or an unconditional abort. Picking
the right one is what makes the check survive (or correctly disappear) in the
right build.

<details>
<summary><b>1 — Precondition on input → <code>require</code></b></summary>

```c
/* RAW — assert vanishes under NDEBUG, so an input check disappears in
   exactly the release build where you still want it. */
void process(Config* cfg, usize n) {
    assert(cfg != NULL);
    assert(n > 0);
    /* ... */
}
```
```c
/* SAFE — require is always-on (off only with -DCANON_NO_REQUIRE) */
void process(Config* cfg, usize n) {
    require(cfg != NULL);
    require_msg(n > 0, "process: n must be > 0");
    /* ... */
}
```
> Buys you: the input check survives into release. `require` / `require_msg`
> are on by default and in `NDEBUG` builds; they compile out only under the
> explicit `-DCANON_NO_REQUIRE` (for when formal proof has covered every call
> site). Use these for things that are a *bug* if they happen — a NULL where
> NULL is forbidden, a violated input range. Use `require_msg` when a message
> aids debugging.

</details>

<details>
<summary><b>2 — Check on your own logic → <code>ensure</code></b></summary>

```c
/* RAW — assert, no signal of whether this is an input check or a self-check */
usize allocated = do_work(pool);
assert(allocated <= pool->capacity);
```
```c
/* SAFE — ensure: debug-only by default, promotable for certified builds */
usize allocated = do_work(pool);
ensure(allocated <= pool->capacity);   /* internal invariant */
```
> Buys you: an intent signal and the right build behavior. `ensure` /
> `ensure_msg` check things your *own* code should guarantee (postconditions,
> invariants). They are on in debug, off under `NDEBUG`, and — importantly —
> promoted back to always-on by `-DCANON_STRICT` (for DO-178C / ISO 26262
> builds where debug checks must survive). Rule of thumb: `require` guards what
> comes *in*; `ensure` checks what your code *produced*.

</details>

<details>
<summary><b>3 — Impossible path → <code>unreachable</code></b></summary>

```c
/* RAW — a default case that "can't happen" but returns garbage if it does */
switch (state) {
    case S_A: return a();
    case S_B: return b();
    default:  return 0;          /* silently wrong if a new state appears */
}
```
```c
/* SAFE — mark it unreachable: panics in debug, optimization hint in release */
switch (state) {
    case S_A: return a();
    case S_B: return b();
    default:  unreachable_msg("invalid state");
}
```
> Buys you: a real signal instead of a fake return value. `canon_unreachable()`
> and `unreachable_msg()` (contract.h) fire the panic handler in debug builds,
> act as a compiler optimization hint in release, and always panic under
> `CANON_STRICT`. Use only for paths that genuinely cannot occur through your
> API — for a recoverable "unexpected input", return an error value instead.
>
> The short name `unreachable()` is the same macro up to C17. In C23 it is the
> standard library's (`<stddef.h>`), a hint only, undefined behaviour if
> reached, and Canon-C does not redefine it. Write `canon_unreachable()` when
> you want the panic in every standard. `CANON_UNREACHABLE_IS_CANON` is
> defined when `unreachable()` is Canon-C's.

</details>

<details>
<summary><b>4 — Unconditional fatal error → <code>panic</code></b></summary>

```c
/* RAW — abort() with no message, or assert(0) which NDEBUG removes */
if (config_unparseable) {
    abort();
}
```
```c
/* SAFE — panic: always-on, carries a message, routes through the handler */
if (config_unparseable) {
    panic("failed to parse configuration");
}
```
> Buys you: an always-on fatal exit with a message, routed through the same
> contract handler as everything else (so a custom handler — e.g. an embedded
> `uart_print` + reset — applies here too). `panic` is never compiled out by
> any flag. Reserve it for genuinely unrecoverable situations; for anything the
> caller could handle, return an error value rather than aborting.

</details>

[↑ Back to constructs](#table-of-c-constructs)

---

<a name="c-staticassert"></a>
## `Compile-time assertion`

[↑ Back to constructs](#table-of-c-constructs)

> Header: `contract.h` (`static_require`). Pulls in `types.h`, so:
> ```c
> #include "core/primitives/contract.h"
> ```

Some assumptions should fail the *build*, not the program — a struct that must
be exactly one cache line, a buffer that must be large enough, a config value
within range. A runtime `assert` for these is both too late and removable;
`static_require` checks them at compile time and can never be disabled.

<details>
<summary><b>1 — Pin a compile-time invariant</b></summary>

```c
/* RAW — the assumption lives in a comment and a runtime check that NDEBUG
   removes; nothing actually enforces it at build time. */
/* Header must stay 64 bytes for the on-wire format! */
assert(sizeof(Header) == 64);          /* too late, and gone under NDEBUG */
```
```c
/* SAFE — checked at compile time; build fails if the assumption breaks */
static_require(sizeof(Header) == 64, header_must_be_64_bytes);
static_require(BUFFER_SIZE >= 1024,   buffer_too_small);
```
> Buys you: the assumption is enforced where it can still be fixed — at
> compile time — and can never be compiled out. `static_require(cond, msg)`
> expands to C11's `_Static_assert` where available, and at C99 to a structure
> that no compiler takes where `cond` is false, for a bit-field of it then has a
> negative width. The `msg` is an **identifier**, not a string: no spaces or
> punctuation (`header_must_be_64_bytes`, not `"must be 64 bytes"`) — it shows
> up verbatim in the compiler error. The condition must be a compile-time
> constant expression; for runtime values, use `require` (see
> [`assert`](#c-assert)).

</details>

[↑ Back to constructs](#table-of-c-constructs)

---
