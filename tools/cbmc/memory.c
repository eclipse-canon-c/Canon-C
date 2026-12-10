/* memory.c -- core/memory.h's twenty-seven functions under CBMC, each
 * against what memory.h says it does, on ranges of up to 16 bytes
 * (tools/cbmc/cbmc.py, VERIFY-219).
 *
 * One harness a function, harness_<function>. A pointer is NULL, or points
 * into an object of OBJ bytes, 16, its bytes CBMC's nondeterministic ones:
 * two ranges in one object, where they may overlap, or in two, at any
 * offsets and of any lengths that fit; mem_swap_buf's three in objects of
 * OBJ_SWAP_BUF bytes, 8. MiniSat did not decide a memcpy or a memmove
 * within one object whose size it keeps symbolic in two minutes, even
 * below 16 bytes, and decides it in a second at a constant 16; and CBMC's
 * memcmp is a loop (VERIFY-219 measured). A size memory.h refuses before
 * it reads, mem_swap's above CANON_MEM_SWAP_MAX, is any. An allocation's
 * size is any, malloc failing as it may, and above CBMC's largest
 * allocation, 2^55 bytes (--malloc-may-fail --malloc-fail-null, cbmc.py's
 * flags for this unit). A byte is checked at any index, a nondeterministic
 * one, inside the range the function writes and outside it, against the
 * bytes before the call; an address comes from any 64-bit integer where
 * the function only computes with it.
 *
 * What each computes is stated here, from memory.h's words, not its code:
 * a copy's bytes those of its source before it, a move's too where the two
 * overlap; a fill's the value as a byte, and every other byte as it was;
 * a comparison by the first byte that differs, as unsigned char, its sign
 * memcmp's; an alignment by shifts and remainders; an allocation NULL, or
 * an object of its size, its own, at offset 0; and mem_free, by CBMC's
 * checks of free and its record of the objects that may leak, none left.
 *
 * A precondition memory.h checks at run time, by require_msg: two regions
 * that overlap where it copies or swaps, mem_swap's size above
 * CANON_MEM_SWAP_MAX, a scratch buffer too small, a destination slice
 * shorter than its source, an alignment not a power of two. Each harness
 * gives those inputs too, and the contract handler here checks that a
 * contract fails exactly where one is broken, and ends the path; a call
 * that returns must have broken none. The preconditions memory.h cannot
 * check, that the memory is there, CBMC's own checks hold to.
 *
 * One path, "hosted": a freestanding build leaves the heap's three out and
 * changes no other function. control_false_claim states something false of
 * mem_copy, and must fail.
 */
#define CANON_CONTRACT_IMPL
#include "core/memory.h"

#include <stdlib.h>

usize nondet_usize(void);
u64 nondet_u64(void);
int nondet_int(void);
_Bool nondet_bool(void);
typedef unsigned __int128 u128;

/* An object's size: OBJ, and mem_swap_buf's, whose three ranges MiniSat
 * decides in seconds at 8 bytes and in four minutes at 16. */
#define OBJ          ((usize)16)
#define OBJ_SWAP_BUF ((usize)8)

/* A precondition memory.h checks is broken: the harness says, before the
 * call, whether one is; the handler checks it is, and ends the path. */
static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract of memory.h fails only where its precondition is broken");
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

/* An object of n bytes, its bytes CBMC's nondeterministic ones. */
static u8 *object_of(usize n)
{
    u8 *p = malloc(n);
    __CPROVER_assume(p != NULL);
    return p;
}

static u8 *object(void) { return object_of(OBJ); }

/* A range of n bytes at offset `at` in an object of len bytes. */
static void any_range(usize len, usize *at, usize *n)
{
    *at = nondet_usize();
    *n = nondet_usize();
    __CPROVER_assume(*at <= len && *n <= len - *at);
}

/* An address from any 64-bit integer. */
static const void *any_address(void)
{
    return (const void *)(uintptr_t)nondet_u64();
}

/* Two ranges' addresses intersect, as integers. */
static _Bool overlap(const void *a, const void *b, usize n)
{
    const u128 ua = (uintptr_t)a, ub = (uintptr_t)b;
    return n > 0u && ua < ub + n && ub < ua + n;
}

/* n is 2^k for a k below 64, and which. */
static _Bool power_of_two(usize n, unsigned *k)
{
    _Bool found = 0;
    for (unsigned s = 0u; s < 64u; s++) {
        if (n == ((usize)1 << s)) { found = 1; *k = s; }
    }
    return found;
}

/* ── Alignment and allocation ─────────────────────────────────────────── */

void harness_mem_regions_overlap(void)
{
    const void *a = any_address(), *b = any_address();
    const usize size = nondet_usize();
    expect(0);
    const _Bool r = mem_regions_overlap(a, b, size);
    returned();
    __CPROVER_assert(r == (a != NULL && b != NULL && overlap(a, b, size)),
                     "the two ranges' addresses intersect, NULL or an empty range never");
}

void harness_mem_alloc(void)
{
    u8 *other = object();
    const usize size = nondet_usize();
    expect(0);
    u8 *p = mem_alloc(size);
    returned();
    __CPROVER_assert(size > 0u || p == NULL, "NULL for 0");
    __CPROVER_assert(p == NULL || (__CPROVER_OBJECT_SIZE(p) == size && __CPROVER_POINTER_OFFSET(p) == 0
                                   && !__CPROVER_same_object(p, other)),
                     "NULL, or an object of size bytes, its own, at offset 0");
}

void harness_mem_free(void)
{
    const usize size = nondet_usize();
    expect(0);
    void *p = mem_alloc(size);
    mem_free(p);
    returned();
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "what mem_alloc gave, freed: no object left to leak");
}

void harness_mem_alloc_array_checked(void)
{
    const usize size = nondet_usize(), count = nondet_usize();
    const u128 total = (u128)size * count;
    expect(0);
    u8 *p = mem_alloc_array_checked(size, count);
    returned();
    __CPROVER_assert(p == NULL || (size > 0u && count > 0u && total <= CANON_USIZE_MAX),
                     "NULL for a zero, or where size times count is above CANON_USIZE_MAX");
    __CPROVER_assert(p == NULL || (__CPROVER_OBJECT_SIZE(p) == total && __CPROVER_POINTER_OFFSET(p) == 0),
                     "else NULL, or an object of size times count bytes, at offset 0");
}

void harness_mem_align(void)
{
    const usize size = nondet_usize();
    const usize a = CANON_DEFAULT_ALIGN;
    expect(0);
    const usize r = mem_align(size);
    returned();
    if (size == 0u) {
        __CPROVER_assert(r == 0u, "0 for 0");
    } else if ((u128)size + (a - 1u) > CANON_USIZE_MAX) {
        __CPROVER_assert(r == CANON_USIZE_MAX, "CANON_USIZE_MAX where the next multiple is above it");
    } else {
        __CPROVER_assert(r % a == 0u && r >= size && r - size < a,
                         "the least multiple of CANON_DEFAULT_ALIGN at least size");
    }
}

void harness_mem_align_to(void)
{
    const usize size = nondet_usize(), alignment = nondet_usize();
    unsigned k = 0u;
    const _Bool pow2 = power_of_two(alignment, &k);
    expect(!pow2);
    const usize r = mem_align_to(size, alignment);
    returned();
    if (size == 0u) {
        __CPROVER_assert(r == 0u, "0 for 0");
    } else if ((u128)size + (alignment - 1u) > CANON_USIZE_MAX) {
        __CPROVER_assert(r == CANON_USIZE_MAX, "CANON_USIZE_MAX where the next multiple is above it");
    } else {
        __CPROVER_assert(((r >> k) << k) == r && r >= size && r - size < alignment,
                         "the least multiple of alignment at least size");
    }
}

void harness_mem_is_aligned(void)
{
    const void *ptr = nondet_bool() ? NULL : any_address();
    const usize alignment = nondet_usize();
    unsigned k = 0u;
    const _Bool pow2 = power_of_two(alignment, &k);
    const usize addr = (usize)(uintptr_t)ptr;
    expect(!pow2);
    const _Bool r = mem_is_aligned(ptr, alignment);
    returned();
    __CPROVER_assert(r == (ptr != NULL && ((addr >> k) << k) == addr),
                     "true exactly when ptr is not NULL and its address a multiple of alignment");
}

void harness_mem_get_alignment(void)
{
    const void *ptr = nondet_bool() ? NULL : any_address();
    const usize addr = (usize)(uintptr_t)ptr;
    unsigned k = 0u;
    expect(0);
    const usize r = mem_get_alignment(ptr);
    returned();
    if (ptr == NULL) {
        __CPROVER_assert(r == 0u, "0 for NULL");
    } else {
        __CPROVER_assert(power_of_two(r, &k) && ((addr >> k) << k) == addr && ((addr >> k) & 1u) == 1u,
                         "the largest power of two the address is a multiple of");
    }
}

void harness_mem_is_power_of_two(void)
{
    const usize n = nondet_usize();
    unsigned k = 0u;
    expect(0);
    const _Bool r = mem_is_power_of_two(n);
    returned();
    __CPROVER_assert(r == power_of_two(n, &k), "true exactly when n is 2^k, k below 64");
}

/* ── Raw memory operations ────────────────────────────────────────────── */

/* Two ranges of one length, in one object or two: their starts, the
 * objects' sizes, and the bytes at index i of each before the call. */
struct two {
    u8 *a, *b;
    usize n, i;
    u8 a_i, b_i;
    u8 *other;          /* a byte of a's object outside both ranges, or NULL */
    u8 other_was;
    u8 *obj_a, *obj_b;  /* the objects, and their sizes */
    usize len_a, len_b;
};

static void any_two_of(usize size, struct two *t)
{
    /* One object of `size` bytes, or two. */
    const usize len_a = size, len_b = size;
    usize at_a, n_a, at_b, n_b;
    u8 *obj_a = object_of(size);
    u8 *obj_b = nondet_bool() ? obj_a : object_of(size);
    any_range(len_a, &at_a, &n_a);
    any_range(len_b, &at_b, &n_b);
    t->n = n_a < n_b ? n_a : n_b;
    t->a = obj_a + at_a;
    t->b = obj_b + at_b;
    t->i = nondet_usize();
    __CPROVER_assume(t->i < t->n || t->n == 0u);
    t->a_i = t->n > 0u ? t->a[t->i] : 0u;
    t->b_i = t->n > 0u ? t->b[t->i] : 0u;
    const usize j = nondet_usize();
    const _Bool outside = j < len_a && (j < at_a || j >= at_a + t->n)
                          && !(obj_b == obj_a && j >= at_b && j < at_b + t->n);
    t->other = outside ? obj_a + j : NULL;
    t->other_was = outside ? obj_a[j] : 0u;
    t->obj_a = obj_a;
    t->obj_b = obj_b;
    t->len_a = len_a;
    t->len_b = len_b;
}

static void any_two(struct two *t) { any_two_of(OBJ, t); }

void harness_mem_copy(void)
{
    struct two t;
    any_two(&t);
    u8 *dest = nondet_bool() ? NULL : t.a;
    const u8 *src = nondet_bool() ? NULL : t.b;
    const _Bool copies = dest != NULL && src != NULL && t.n > 0u;
    expect(copies && overlap(dest, src, t.n));
    mem_copy(dest, src, t.n);
    returned();
    __CPROVER_assert(!copies || t.a[t.i] == t.b_i, "each byte its source's");
    __CPROVER_assert(copies || t.n == 0u || t.a[t.i] == t.a_i, "nothing written for NULL or 0");
    __CPROVER_assert(t.other == NULL || *t.other == t.other_was, "no byte outside the range written");
}

void harness_mem_move(void)
{
    struct two t;
    any_two(&t);
    u8 *dest = nondet_bool() ? NULL : t.a;
    const u8 *src = nondet_bool() ? NULL : t.b;
    const _Bool moves = dest != NULL && src != NULL && t.n > 0u;
    expect(0);
    mem_move(dest, src, t.n);
    returned();
    __CPROVER_assert(!moves || t.a[t.i] == t.b_i, "each byte its source's before the move, overlapping or not");
    __CPROVER_assert(moves || t.n == 0u || t.a[t.i] == t.a_i, "nothing written for NULL or 0");
    __CPROVER_assert(t.other == NULL || *t.other == t.other_was, "no byte outside the range written");
}

/* One range in one object: its start, size, a byte inside and one outside. */
struct one {
    u8 *p;
    usize n, i;
    u8 i_was;
    u8 *other;
    u8 other_was;
};

static void any_one(struct one *o)
{
    const usize len = OBJ;
    usize at, n;
    u8 *obj = object();
    any_range(len, &at, &n);
    o->p = obj + at;
    o->n = n;
    o->i = nondet_usize();
    __CPROVER_assume(o->i < n || n == 0u);
    o->i_was = n > 0u ? o->p[o->i] : 0u;
    const usize j = nondet_usize();
    const _Bool outside = j < len && (j < at || j >= at + n);
    o->other = outside ? obj + j : NULL;
    o->other_was = outside ? obj[j] : 0u;
}

static void filled(const struct one *o, _Bool writes, u8 value)
{
    __CPROVER_assert(!writes || o->p[o->i] == value, "each byte of the range the value");
    __CPROVER_assert(writes || o->n == 0u || o->p[o->i] == o->i_was, "nothing written for NULL or 0");
    __CPROVER_assert(o->other == NULL || *o->other == o->other_was, "no byte outside the range written");
}

void harness_mem_zero(void)
{
    struct one o;
    any_one(&o);
    u8 *p = nondet_bool() ? NULL : o.p;
    expect(0);
    mem_zero(p, o.n);
    returned();
    filled(&o, p != NULL && o.n > 0u, 0u);
}

void harness_mem_secure_zero(void)
{
    struct one o;
    any_one(&o);
    u8 *p = nondet_bool() ? NULL : o.p;
    expect(0);
    mem_secure_zero(p, o.n);
    returned();
    filled(&o, p != NULL && o.n > 0u, 0u);
}

void harness_mem_set(void)
{
    struct one o;
    any_one(&o);
    u8 *p = nondet_bool() ? NULL : o.p;
    const int value = nondet_int();
    expect(0);
    mem_set(p, value, o.n);
    returned();
    filled(&o, p != NULL && o.n > 0u, (u8)value);
}

/* The order memcmp gives two ranges: the first byte that differs, as
 * unsigned char, or 0 where none does. */
static int byte_order(const u8 *a, const u8 *b, usize n)
{
    for (usize i = 0u; i < n; i++) {
        if (a[i] != b[i]) { return a[i] < b[i] ? -1 : 1; }
    }
    return 0;
}

static int sign(int x) { return (x > 0) - (x < 0); }

void harness_mem_compare(void)
{
    struct two t;
    any_two(&t);
    const u8 *a = nondet_bool() ? NULL : t.a;
    const u8 *b = nondet_bool() ? NULL : (nondet_bool() ? a : t.b);
    expect(0);
    const int r = mem_compare(a, b, t.n);
    returned();
    if (a == b) {
        __CPROVER_assert(r == 0, "0 for one pointer twice, NULL included");
    } else if (a == NULL || b == NULL) {
        __CPROVER_assert(r == (a == NULL ? -1 : 1), "NULL before any other pointer");
    } else {
        __CPROVER_assert(sign(r) == byte_order(a, b, t.n),
                         "the order of the first byte that differs, as unsigned char; 0 where none does");
    }
}

void harness_mem_equal(void)
{
    struct two t;
    any_two(&t);
    const u8 *a = nondet_bool() ? NULL : t.a;
    const u8 *b = nondet_bool() ? NULL : (nondet_bool() ? a : t.b);
    expect(0);
    const _Bool r = mem_equal(a, b, t.n);
    returned();
    __CPROVER_assert(r == (a == b || (a != NULL && b != NULL && byte_order(a, b, t.n) == 0)),
                     "true for one pointer twice, and for two whose bytes are equal; false for one NULL");
}

static _Bool all(const u8 *p, u8 v, usize n)
{
    for (usize i = 0u; i < n; i++) {
        if (p[i] != v) { return 0; }
    }
    return 1;
}

void harness_mem_is_all(void)
{
    struct one o;
    any_one(&o);
    const u8 *p = nondet_bool() ? NULL : o.p;
    const int value = nondet_int();
    expect(0);
    const _Bool r = mem_is_all(p, value, o.n);
    returned();
    __CPROVER_assert(r == (p != NULL && o.n > 0u && all(p, (u8)value, o.n)),
                     "true exactly when each byte is the value as a byte; false for NULL or 0");
}

void harness_mem_is_zero(void)
{
    struct one o;
    any_one(&o);
    const u8 *p = nondet_bool() ? NULL : o.p;
    expect(0);
    const _Bool r = mem_is_zero(p, o.n);
    returned();
    __CPROVER_assert(r == (p != NULL && o.n > 0u && all(p, 0u, o.n)),
                     "true exactly when each byte is 0; false for NULL or 0");
}

void harness_mem_swap(void)
{
    struct two t;
    any_two(&t);
    u8 *a = nondet_bool() ? NULL : t.a;
    u8 *b = nondet_bool() ? NULL : t.b;
    /* The ranges' length, or any size above CANON_MEM_SWAP_MAX, which
     * mem_swap refuses before it reads. */
    const usize size = nondet_usize();
    __CPROVER_assume(size == t.n || size > CANON_MEM_SWAP_MAX);
    const _Bool swaps = a != NULL && b != NULL && size > 0u;
    expect(swaps && (size > CANON_MEM_SWAP_MAX || overlap(a, b, size)));
    mem_swap(a, b, size);
    returned();
    __CPROVER_assert(!swaps || (t.a[t.i] == t.b_i && t.b[t.i] == t.a_i), "each byte the other's");
    __CPROVER_assert(swaps || t.n == 0u || (t.a[t.i] == t.a_i && t.b[t.i] == t.b_i), "nothing written for NULL or 0");
    __CPROVER_assert(t.other == NULL || *t.other == t.other_was, "no byte outside the ranges written");
}

void harness_mem_swap_buf(void)
{
    struct two t;
    any_two_of(OBJ_SWAP_BUF, &t);
    /* The scratch in a's object or b's where they are two, and in its own
     * where a and b share one: no three ranges in one object. */
    usize at_s, n_s;
    const int where = nondet_int();
    u8 *obj_s = t.obj_a != t.obj_b && where == 0 ? t.obj_a
              : (t.obj_a != t.obj_b && where == 1 ? t.obj_b : object_of(OBJ_SWAP_BUF));
    any_range(OBJ_SWAP_BUF, &at_s, &n_s);
    __CPROVER_assume(n_s >= t.n);          /* the scratch's memory is there */
    u8 *a = nondet_bool() ? NULL : t.a;
    u8 *b = nondet_bool() ? NULL : t.b;
    u8 *scratch = nondet_bool() ? NULL : obj_s + at_s;
    const usize scratch_len = nondet_usize();
    const _Bool swaps = a != NULL && b != NULL && scratch != NULL && t.n > 0u;
    expect(swaps && (scratch_len < t.n || overlap(a, b, t.n) || overlap(a, scratch, t.n)
                     || overlap(b, scratch, t.n)));
    mem_swap_buf(a, b, t.n, scratch, scratch_len);
    returned();
    __CPROVER_assert(!swaps || (t.a[t.i] == t.b_i && t.b[t.i] == t.a_i), "each byte the other's");
    __CPROVER_assert(swaps || t.n == 0u || (t.a[t.i] == t.a_i && t.b[t.i] == t.b_i), "nothing written for NULL or 0");
}

/* ── bytes_t and cbytes_t ─────────────────────────────────────────────── */

/* Two slices, each of its own length, in one object or two. */
struct slices {
    u8 *a, *b;
    usize len_a, len_b, i;
    u8 a_i, b_i;
};

static void any_slices(struct slices *s)
{
    /* One object, or two. */
    usize at_a, at_b;
    u8 *obj_a = object();
    u8 *obj_b = nondet_bool() ? obj_a : object();
    any_range(OBJ, &at_a, &s->len_a);
    any_range(OBJ, &at_b, &s->len_b);
    s->a = obj_a + at_a;
    s->b = obj_b + at_b;
    s->i = nondet_usize();
    const usize n = s->len_a < s->len_b ? s->len_a : s->len_b;
    __CPROVER_assume(s->i < n || n == 0u);
    s->a_i = n > 0u ? s->a[s->i] : 0u;
    s->b_i = n > 0u ? s->b[s->i] : 0u;
}

void harness_mem_copy_bytes(void)
{
    struct slices s;
    any_slices(&s);
    const bytes_t dest = { nondet_bool() ? NULL : s.a, s.len_a };
    const cbytes_t src = { nondet_bool() ? NULL : s.b, s.len_b };
    const _Bool copies = dest.ptr != NULL && src.ptr != NULL && src.len > 0u;
    expect(copies && (dest.len < src.len || overlap(dest.ptr, src.ptr, src.len)));
    const usize r = mem_copy_bytes(dest, src);
    returned();
    __CPROVER_assert(r == (copies ? src.len : 0u), "src.len bytes copied, or 0 for NULL or an empty source");
    __CPROVER_assert(!copies || s.i >= src.len || s.a[s.i] == s.b_i, "each byte its source's");
}

void harness_mem_move_bytes(void)
{
    struct slices s;
    any_slices(&s);
    const bytes_t dest = { nondet_bool() ? NULL : s.a, s.len_a };
    const cbytes_t src = { nondet_bool() ? NULL : s.b, s.len_b };
    const _Bool moves = dest.ptr != NULL && src.ptr != NULL && src.len > 0u;
    expect(moves && dest.len < src.len);
    const usize r = mem_move_bytes(dest, src);
    returned();
    __CPROVER_assert(r == (moves ? src.len : 0u), "src.len bytes moved, or 0 for NULL or an empty source");
    __CPROVER_assert(!moves || s.i >= src.len || s.a[s.i] == s.b_i,
                     "each byte its source's before the move, overlapping or not");
}

void harness_mem_zero_bytes(void)
{
    struct one o;
    any_one(&o);
    const bytes_t b = { nondet_bool() ? NULL : o.p, o.n };
    expect(0);
    mem_zero_bytes(b);
    returned();
    filled(&o, b.ptr != NULL && o.n > 0u, 0u);
}

void harness_mem_set_bytes(void)
{
    struct one o;
    any_one(&o);
    const bytes_t b = { nondet_bool() ? NULL : o.p, o.n };
    const int value = nondet_int();
    expect(0);
    mem_set_bytes(b, value);
    returned();
    filled(&o, b.ptr != NULL && o.n > 0u, (u8)value);
}

void harness_mem_equal_bytes(void)
{
    struct slices s;
    any_slices(&s);
    const cbytes_t a = { nondet_bool() ? NULL : s.a, s.len_a };
    const _Bool same = nondet_bool();
    const cbytes_t b = { same ? a.ptr : (nondet_bool() ? NULL : s.b), same ? a.len : s.len_b };
    expect(0);
    const _Bool r = mem_equal_bytes(a, b);
    returned();
    __CPROVER_assert(r == (a.len == b.len && (a.len == 0u || a.ptr == b.ptr
                                              || (a.ptr != NULL && b.ptr != NULL
                                                  && byte_order(a.ptr, b.ptr, a.len) == 0))),
                     "false for two lengths; true for two empty views wherever they point, for one pointer, "
                     "and for two whose bytes are equal");
}

void harness_mem_is_zero_bytes(void)
{
    struct one o;
    any_one(&o);
    const cbytes_t b = { nondet_bool() ? NULL : o.p, o.n };
    expect(0);
    const _Bool r = mem_is_zero_bytes(b);
    returned();
    __CPROVER_assert(r == (b.ptr != NULL && b.len > 0u && all(b.ptr, 0u, b.len)),
                     "true exactly when each byte is 0; false for NULL or empty");
}

void harness_mem_secure_zero_bytes(void)
{
    struct one o;
    any_one(&o);
    const bytes_t b = { nondet_bool() ? NULL : o.p, o.n };
    expect(0);
    mem_secure_zero_bytes(b);
    returned();
    filled(&o, b.ptr != NULL && o.n > 0u, 0u);
}

void control_false_claim(void)
{
    struct two t;
    any_two(&t);
    expect(overlap(t.a, t.b, t.n));
    mem_copy(t.a, t.b, t.n);
    returned();
    __CPROVER_assert(t.n == 0u || t.b[t.i] != t.b_i, "false: mem_copy changes its source");
}
