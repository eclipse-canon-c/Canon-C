/* bitset.c -- the bitset's ten functions whose goals WP leaves
 * unproved, and eight whose answer no contract states, under CBMC, each
 * against what data/bitset.h says it does (tools/cbmc/cbmc.py, VERIFY-261,
 * VERIFY-431).
 *
 * WP's unit frama-c-bitset leaves 20 goals of the bitset's own in ten
 * functions: bitset_init, bitset_clear_padding, bitset_set, bitset_clear,
 * bitset_toggle, bitset_clear_all, bitset_set_all, bitset_as_bytes,
 * bitset_as_cbytes and bitset_as_borrowed_bytes. One harness a function,
 * harness_<function>. cbmc.py's check holds the ten to the goals
 * frama-c-bitset pins. Until VERIFY-444 bitset_find_next and
 * bitset_find_next_option left a goal each.
 *
 * bits.h gives the range of a count of bits and of a place in a word, and no
 * more. So the contracts of bitset_count, bitset_is_full, bitset_find_first,
 * bitset_find_next and bitset_find_last, and of the three _option forms, cannot
 * say what these answer, though WP proves all that they do say.
 *
 * A Bitset is NULL, or one whose words are NULL, a zero-initialised one,
 * which each function but init and clear_padding handles as NULL, or a
 * live one: a capacity of 1 to 192 bits, BITSET_WORD_COUNT of it words in
 * an object of 3, every word any value; its padding, the bits from its
 * capacity to its words' end, zero where the function requires it
 * (bitset_pad: set, clear and toggle). An index, a prev and a capacity are
 * any. A bit is checked at an index any, the one a function writes and
 * every other.
 *
 * What each does is stated here, from bitset.h's words, not its code:
 * init stores words and capacity, its word count BITSET_WORD_COUNT of
 * the capacity, and zeroes those words; clear_padding zeroes the padding
 * and keeps every bit below the capacity; set, clear and toggle set, clear
 * or invert bit i, and keep every other bit; clear_all clears every word;
 * set_all sets every bit below the capacity, the padding zero;
 * find_next gives the least set bit above prev and below the capacity, or
 * BITSET_NPOS if there is none; find_next_option Some of it or None; count
 * how many bits are set, said as 0 for none and one more with one bit more, and
 * is_full whether each bit below the capacity is set,
 * find_first the least set bit and find_last the greatest, in sets whose
 * padding is zero, as every function of the bitset leaves it; the
 * three views cover the words, word count times 8 bytes, the borrowed one
 * tagged with the Bitset. For NULL and for NULL words, each changes
 * nothing, the finds give BITSET_NPOS or None, and the views are empty.
 * No word past the word count is written.
 *
 * The bitset checks with require_msg that init's arguments and an index
 * are in range, and that clear_padding is not given NULL: on "default" a
 * contract fails exactly where one of those is broken; on "no_require"
 * (CANON_NO_REQUIRE), the build the proofs make, the preconditions hold.
 * The Bitset is a static object, as the vector is in vec.c; its words an
 * object allocated by its size in bytes (below). The control: a false
 * claim, which CBMC must refute.
 */
#define CANON_CONTRACT_IMPL
#include "data/bitset.h"
#include <stdlib.h>

usize nondet_usize(void);
u64 nondet_u64(void);
_Bool nondet_bool(void);
int nondet_int(void);

/* The words an object holds, and the bits they hold. The object is
 * allocated by its size in bytes, which CBMC types as bytes: into one it
 * types as u64s, one of WORDS words, its memset of a size it keeps
 * symbolic, mem_zero's and mem_set's, leaves a word it writes as it was
 * (VERIFY-261 measured; memmove's and memcpy's likewise, VERIFY-259). */
#define WORDS ((usize)3)
#define BITS (WORDS * BITSET_BITS_PER_WORD)
#define OBJ_BYTES ((usize)24)
typedef char obj_bytes_hold_words[(WORDS * sizeof(u64) == OBJ_BYTES) ? 1 : -1];

/* bitset.h checks with require_msg: unless CANON_NO_REQUIRE is defined. */
#ifdef CANON_NO_REQUIRE
#define REQUIRES 0
#else
#define REQUIRES 1
#endif

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract of bitset.h fails only where its precondition is broken");
    __CPROVER_assume(0);
}

static void expect(_Bool is_broken)
{
    contract_set_handler(contract_fails);
    broken = is_broken;
}

static void returned(void)
{
    __CPROVER_assert(!broken, "a broken precondition is caught");
}

/* ── Bitsets ─────────────────────────────────────────────────────────── */

static Bitset the_bitset;
static u64 *the_words;

/* A Bitset and what it held: NULL (null), its words NULL (unbacked), or
 * live; the words as they were, and its fields. */
struct a_bitset {
    Bitset *bs;
    _Bool live;
    u64 old[WORDS];
    Bitset was;
};

static _Bool bit_of(const u64 *words, usize i)
{
    return ((words[i / BITSET_BITS_PER_WORD] >> (i % BITSET_BITS_PER_WORD)) & 1u) != 0u;
}

/* Its padding zero: bitset_pad. */
static _Bool padded(const Bitset *bs)
{
    return bs->capacity % BITSET_BITS_PER_WORD == 0u
        || (bs->words[bs->word_count - 1u] >> (bs->capacity % BITSET_BITS_PER_WORD)) == 0u;
}

static void any_bitset(struct a_bitset *a, _Bool pad)
{
    the_words = malloc(OBJ_BYTES);
    __CPROVER_assume(the_words != NULL);
    for (usize k = 0; k < WORDS; k++) {
        the_words[k] = nondet_u64();
        a->old[k] = the_words[k];
    }
    const int kind = nondet_int();
    __CPROVER_assume(kind >= 0 && kind <= 2);
    the_bitset.capacity = nondet_usize();
    the_bitset.word_count = nondet_usize();
    the_bitset.words = NULL;
    a->live = kind == 2;
    if (a->live) {
        __CPROVER_assume(the_bitset.capacity >= 1u && the_bitset.capacity <= BITS);
        the_bitset.words = the_words;
        the_bitset.word_count = BITSET_WORD_COUNT(the_bitset.capacity);
        if (pad) {
            __CPROVER_assume(padded(&the_bitset));
        }
    }
    a->was = the_bitset;
    a->bs = kind == 0 ? NULL : &the_bitset;
}

/* Its fields as they were. */
static _Bool fields_kept(const struct a_bitset *a)
{
    return the_bitset.words == a->was.words
        && the_bitset.capacity == a->was.capacity
        && the_bitset.word_count == a->was.word_count;
}

/* Nothing written: the words and the fields as they were. */
static _Bool untouched(const struct a_bitset *a, usize k)
{
    return the_words[k] == a->old[k] && fields_kept(a);
}

static usize any_word(void)
{
    const usize k = nondet_usize();
    __CPROVER_assume(k < WORDS);
    return k;
}

static usize any_bit(void)
{
    const usize j = nondet_usize();
    __CPROVER_assume(j < BITS);
    return j;
}

/* ── The twelve ──────────────────────────────────────────────────────── */

void harness_bitset_init(void)
{
    static Bitset b;
    u64 *const w = malloc(OBJ_BYTES);
    __CPROVER_assume(w != NULL);
    u64 old[WORDS];
    for (usize k = 0; k < WORDS; k++) {
        w[k] = nondet_u64();
        old[k] = w[k];
    }
    Bitset *const bs = nondet_bool() ? NULL : &b;
    u64 *const words = nondet_bool() ? NULL : w;
    const usize capacity = nondet_usize();
    const _Bool ok = bs != NULL && words != NULL && capacity > 0u
                     && capacity <= (CANON_USIZE_MAX - 63u);
    /* The object holds WORDS words: a capacity it checks it may be given,
     * one it passes, the object holds. */
    __CPROVER_assume(!ok || capacity <= BITS);
    if (!REQUIRES) {
        __CPROVER_assume(ok);
    }
    expect(!ok);
    bitset_init(bs, words, capacity);
    returned();
    __CPROVER_assert(b.words == w && b.capacity == capacity
                     && b.word_count == (capacity + 63u) / 64u,
                     "its words and capacity stored, its word count the capacity's");
    const usize k = any_word();
    __CPROVER_assert(k < b.word_count ? w[k] == 0u : w[k] == old[k],
                     "its words zero, no word past them written");
}

void harness_bitset_clear_padding(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    __CPROVER_assume(a.bs == NULL || a.live);
    const _Bool ok = a.bs != NULL;
    if (!REQUIRES) {
        __CPROVER_assume(ok);
    }
    expect(!ok);
    bitset_clear_padding(a.bs);
    returned();
    const usize j = any_bit();
    __CPROVER_assert(j / BITSET_BITS_PER_WORD >= a.was.word_count ? the_words[j / BITSET_BITS_PER_WORD] == a.old[j / BITSET_BITS_PER_WORD]
                     : j < a.was.capacity ? bit_of(the_words, j) == bit_of(a.old, j) : !bit_of(the_words, j),
                     "every bit below the capacity kept, the padding zero, no word past them written");
    __CPROVER_assert(fields_kept(&a), "its fields kept");
}

static void single(int op)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    const usize i = nondet_usize();
    const _Bool ok = !a.live || i < a.was.capacity;
    if (!REQUIRES) {
        __CPROVER_assume(ok);
    }
    expect(!ok);
    if (op == 0) {
        bitset_set(a.bs, i);
    } else if (op == 1) {
        bitset_clear(a.bs, i);
    } else {
        bitset_toggle(a.bs, i);
    }
    returned();
    const usize j = any_bit();
    if (!a.live) {
        __CPROVER_assert(untouched(&a, j / BITSET_BITS_PER_WORD), "for NULL, or NULL words, nothing changed");
    } else if (j == i) {
        if (op == 0) {
            __CPROVER_assert(bit_of(the_words, i), "bit i set");
        } else if (op == 1) {
            __CPROVER_assert(!bit_of(the_words, i), "bit i cleared");
        } else {
            __CPROVER_assert(bit_of(the_words, i) == !bit_of(a.old, i), "bit i inverted");
        }
    } else {
        __CPROVER_assert(bit_of(the_words, j) == bit_of(a.old, j), "every other bit kept");
    }
    __CPROVER_assert(!a.live || padded(&the_bitset), "the padding still zero");
    __CPROVER_assert(fields_kept(&a), "its fields kept");
}

void harness_bitset_set(void) { single(0); }
void harness_bitset_clear(void) { single(1); }
void harness_bitset_toggle(void) { single(2); }

void harness_bitset_clear_all(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    expect(0);
    bitset_clear_all(a.bs);
    returned();
    const usize k = any_word();
    __CPROVER_assert(a.live && k < a.was.word_count ? the_words[k] == 0u : untouched(&a, k),
                     "its words zero, no word past them written; for NULL, or NULL words, nothing changed");
    __CPROVER_assert(fields_kept(&a), "its fields kept");
}

void harness_bitset_set_all(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    expect(0);
    bitset_set_all(a.bs);
    returned();
    const usize j = any_bit();
    const usize k = j / BITSET_BITS_PER_WORD;
    __CPROVER_assert(a.live && k < a.was.word_count ? bit_of(the_words, j) == (j < a.was.capacity)
                     : untouched(&a, k),
                     "every bit below the capacity set, the padding zero, no word past them written; for NULL, or NULL words, nothing changed");
    __CPROVER_assert(fields_kept(&a), "its fields kept");
}

/* What find_next must give: the least set bit above prev and below the
 * capacity, BITSET_NPOS if there is none, and for NULL. */
static void found_next(const struct a_bitset *a, usize prev, _Bool some, usize r)
{
    const usize j = any_bit();
    if (!a->live) {
        __CPROVER_assert(!some, "for NULL, or NULL words, none");
        return;
    }
    __CPROVER_assert(!some || (prev < r && r < a->was.capacity && bit_of(the_words, r)),
                     "a set bit above prev, below the capacity");
    __CPROVER_assert(!(prev < j && j < a->was.capacity && bit_of(the_words, j)) || (some && r <= j),
                     "the least: no set bit above prev before it, and none only where there is none");
    __CPROVER_assert(untouched(a, j / BITSET_BITS_PER_WORD), "nothing written");
}

void harness_bitset_find_next(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    const usize prev = nondet_usize();
    expect(0);
    const usize r = bitset_find_next(a.bs, prev);
    returned();
    found_next(&a, prev, r != BITSET_NPOS, r);
}

void harness_bitset_find_next_option(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    const usize prev = nondet_usize();
    expect(0);
    const option_usize r = bitset_find_next_option(a.bs, prev);
    returned();
    found_next(&a, prev, r.has_value, r.value);
}

void harness_bitset_as_bytes(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    expect(0);
    const bytes_t v = bitset_as_bytes(a.bs);
    returned();
    __CPROVER_assert(a.live ? v.ptr == (u8 *)the_words && v.len == a.was.word_count * 8u
                     : v.ptr == NULL && v.len == 0u,
                     "its words, word count times 8 bytes; for NULL, or NULL words, the empty view");
    __CPROVER_assert(untouched(&a, any_word()), "nothing written");
}

void harness_bitset_as_cbytes(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    expect(0);
    const cbytes_t v = bitset_as_cbytes(a.bs);
    returned();
    __CPROVER_assert(a.live ? v.ptr == (const u8 *)the_words && v.len == a.was.word_count * 8u
                     : v.ptr == NULL && v.len == 0u,
                     "its words, word count times 8 bytes; for NULL, or NULL words, the empty view");
    __CPROVER_assert(untouched(&a, any_word()), "nothing written");
}

void harness_bitset_as_borrowed_bytes(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    expect(0);
    const borrowed_bytes v = bitset_as_borrowed_bytes(a.bs);
    returned();
    __CPROVER_assert(a.live ? v.bytes.ptr == (const u8 *)the_words && v.bytes.len == a.was.word_count * 8u
                              && v.source == a.bs
                     : v.bytes.ptr == NULL && v.bytes.len == 0u && v.source == NULL,
                     "its words, word count times 8 bytes, tagged with the Bitset; for NULL, or NULL words, the empty view");
    __CPROVER_assert(untouched(&a, any_word()), "nothing written");
}

/* ── Six whose answer no contract states (VERIFY-431) ────────────────── */

/* A count is known by two things: it is 0 where no bit is set, and one more
 * where one bit more is. */
void harness_bitset_count(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const usize r = bitset_count(a.bs);
    returned();
    __CPROVER_assert(a.live || r == 0u, "for NULL, or NULL words, 0");
    __CPROVER_assert(untouched(&a, any_word()), "nothing written");
    if (!a.live) {
        return;
    }
    _Bool none = 1;
    for (usize k = 0; k < WORDS; k++) {
        none = none && (k >= a.was.word_count || a.old[k] == 0u);
    }
    __CPROVER_assert(!none || r == 0u, "0 where no bit is set");
    const usize i = any_bit();
    __CPROVER_assume(i < a.was.capacity && !bit_of(the_words, i));
    the_words[i / BITSET_BITS_PER_WORD] |= (u64)1 << (i % BITSET_BITS_PER_WORD);
    __CPROVER_assert(bitset_count(a.bs) == r + 1u, "and one more with one bit more");
}

void harness_bitset_is_full(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const bool r = bitset_is_full(a.bs);
    returned();
    _Bool all = a.live;
    for (usize k = 0; k < WORDS; k++) {
        if (a.live && k < a.was.word_count) {
            const usize past = a.was.capacity % BITSET_BITS_PER_WORD;
            const u64 whole = k + 1u == a.was.word_count && past != 0u ? ((u64)1 << past) - 1u : ~(u64)0;
            all = all && a.old[k] == whole;
        }
    }
    __CPROVER_assert(r == all, "true exactly when each bit below the capacity is set; for NULL, or NULL words, false");
    __CPROVER_assert(untouched(&a, any_word()), "nothing written");
}

/* What find_first and find_last must give: a set bit, the least or the
 * greatest, BITSET_NPOS if there is none, and for NULL. */
static void found_end(const struct a_bitset *a, _Bool last, _Bool some, usize r)
{
    const usize j = any_bit();
    if (!a->live) {
        __CPROVER_assert(!some, "for NULL, or NULL words, none");
        return;
    }
    __CPROVER_assert(!some || (r < a->was.capacity && bit_of(the_words, r)), "a set bit, below the capacity");
    __CPROVER_assert(!(j < a->was.capacity && bit_of(the_words, j)) || (some && (last ? j <= r : r <= j)),
                     "the least, or the greatest: no set bit beyond it, and none only where there is none");
    __CPROVER_assert(untouched(a, j / BITSET_BITS_PER_WORD), "nothing written");
}

void harness_bitset_find_first(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const usize r = bitset_find_first(a.bs);
    returned();
    found_end(&a, 0, r != BITSET_NPOS, r);
}

void harness_bitset_find_last(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const usize r = bitset_find_last(a.bs);
    returned();
    found_end(&a, 1, r != BITSET_NPOS, r);
}

void harness_bitset_find_first_option(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const option_usize r = bitset_find_first_option(a.bs);
    returned();
    found_end(&a, 0, r.has_value, r.value);
}

void harness_bitset_find_last_option(void)
{
    struct a_bitset a;
    any_bitset(&a, 1);
    expect(0);
    const option_usize r = bitset_find_last_option(a.bs);
    returned();
    found_end(&a, 1, r.has_value, r.value);
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    struct a_bitset a;
    any_bitset(&a, 0);
    const usize prev = nondet_usize();
    expect(0);
    const usize r = bitset_find_next(a.bs, prev);
    returned();
    __CPROVER_assert(!a.live || r != BITSET_NPOS, "false: a live bitset always has a next set bit");
}
