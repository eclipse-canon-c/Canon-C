/* slice.c -- core/slice.h's forty-one functions under CBMC, each against
 * what slice.h says it does, on views into objects of up to 16 bytes
 * (tools/cbmc/cbmc.py, VERIFY-227).
 *
 * One harness a function, harness_<function>: bytes_t's, cbytes_t's and
 * str_t's twenty-seven, and the fourteen DEFINE_SLICE generates, here for
 * an element type `elem`, slice_elem_from to slice_elem_as_cbytes. A view
 * is any the type's invariant allows: NULL and length 0, or a pointer into
 * an object of OBJ bytes, 16, or of ELEMS elements, 8, at any offset, of
 * any length that fits, its bytes CBMC's nondeterministic ones; where a
 * function reads two views, they are in one object, where they may overlap,
 * or in two. Where a function only computes with a view, its length is any
 * its contract allows: slice_elem_as_bytes's up to SIZE_MAX bytes.
 *
 * What each computes is stated here, from slice.h's words, not its code
 * nor its contract: a view from a pointer and a length is that pointer and
 * that length, and an empty view NULL and 0; a sub-view [start, end) the
 * bytes from start to end clamped to the length, or empty where it has
 * none (slice, take, skip); an element or byte at an index its address, or
 * NULL out of bounds; two views equal exactly when their lengths are and
 * their bytes are, two empty views wherever they point (VERIFY-225); a
 * prefix or suffix found exactly when it is no longer and its bytes are
 * the view's first or last; a C string's view its characters before the
 * first NUL; and a byte view of elements their bytes, sizeof(elem) each.
 *
 * A precondition slice.h checks at run time: by require_msg, a NULL pointer
 * with a length that is not 0 given to bytes_from, cbytes_from, str_from
 * or slice_elem_from, checked on every path; by ensure_msg, an index out
 * of bounds or a NULL view given to slice_elem_get_unchecked, checked
 * unless NDEBUG is defined. Each harness gives those inputs too, and the
 * contract handler here checks that a contract fails exactly where one is
 * broken, and ends the path; a call that returns must have broken none.
 *
 * Three paths: "default"; "ndebug" (NDEBUG), where
 * slice_elem_get_unchecked checks nothing and its harness gives it only
 * what its contract asks; and "odd", `elem` a struct of three bytes, whose
 * size no power of two divides, where "default" has i32. The control: a
 * false claim, which CBMC must refute on each path.
 */
#define CANON_CONTRACT_IMPL
#include "core/slice.h"

#include <stdint.h>
#include <stdlib.h>

usize nondet_usize(void);
_Bool nondet_bool(void);
typedef unsigned __int128 u128;

#ifdef SLICE_ELEM_ODD
typedef struct { u8 b[3]; } elem;
#else
typedef i32 elem;
#endif
DEFINE_SLICE(elem)

/* An object's size: OBJ bytes, ELEMS elements. */
#define OBJ   ((usize)16)
#define ELEMS ((usize)8)

/* slice_elem_get_unchecked checks, as ensure_msg does: unless NDEBUG is
 * defined, or always with CANON_STRICT. */
#if defined(CANON_STRICT) || !defined(NDEBUG)
#define ENSURES 1
#else
#define ENSURES 0
#endif

/* ── The handler, as in memory.c ─────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract of slice.h fails only where its precondition is broken");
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

/* ── Objects and views ───────────────────────────────────────────────── */

/* An object of n bytes, its bytes CBMC's nondeterministic ones. */
static void *object_of(usize n)
{
    void *p = malloc(n);
    __CPROVER_assume(p != NULL);
    return p;
}

static u8 *bytes_object(void) { return object_of(OBJ); }
static char *chars_object(void) { return object_of(OBJ); }
static elem *elems_object(void) { return object_of(ELEMS * sizeof(elem)); }

/* A range in an object of len units: an offset and a length that fit. */
static void any_range(usize len, usize *at, usize *n)
{
    *at = nondet_usize();
    *n = nondet_usize();
    __CPROVER_assume(*at <= len && *n <= len - *at);
}

/* A view its type's invariant and validity allow: NULL and 0, or a range of
 * the object. */
static bytes_t any_bytes(u8 *obj)
{
    usize at, n;
    any_range(OBJ, &at, &n);
    return nondet_bool() ? (bytes_t){ NULL, 0u } : (bytes_t){ obj + at, n };
}

static cbytes_t any_cbytes(const u8 *obj)
{
    usize at, n;
    any_range(OBJ, &at, &n);
    return nondet_bool() ? (cbytes_t){ NULL, 0u } : (cbytes_t){ obj + at, n };
}

static str_t any_str(const char *obj)
{
    usize at, n;
    any_range(OBJ, &at, &n);
    return nondet_bool() ? (str_t){ NULL, 0u } : (str_t){ obj + at, n };
}

static slice_elem any_slice(elem *obj)
{
    usize at, n;
    any_range(ELEMS, &at, &n);
    return nondet_bool() ? (slice_elem){ NULL, 0u } : (slice_elem){ obj + at, n };
}

/* A view the invariant allows that need not be readable: NULL and 0, or a
 * pointer into the object with any length. */
static bytes_t any_bytes_unread(u8 *obj)
{
    return nondet_bool() ? (bytes_t){ NULL, 0u } : (bytes_t){ obj + (nondet_usize() % OBJ), nondet_usize() };
}

/* A pointer NULL or into the object, and a length: any where the pointer is
 * NULL, one that fits where it is not; whether the pair breaks the
 * precondition require_msg checks. */
static _Bool any_pointer_and_length(void *obj, usize size, usize unit, void **p, usize *n)
{
    usize at;
    any_range(size, &at, n);
    if (nondet_bool()) {
        *p = NULL;
        *n = nondet_usize();
    } else {
        *p = (u8 *)obj + at * unit;
    }
    return *p == NULL && *n != 0u;
}

/* The n bytes at p and q are the same; none to compare for n = 0. */
static _Bool same(const void *p, const void *q, usize n)
{
    const u8 *a = p;
    const u8 *b = q;
    for (usize i = 0u; i < n; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static usize min_of(usize a, usize b) { return a < b ? a : b; }

/* ── bytes_t and cbytes_t ────────────────────────────────────────────── */

void harness_bytes_from(void)
{
    void *p;
    usize n;
    expect(any_pointer_and_length(bytes_object(), OBJ, 1u, &p, &n));
    const bytes_t r = bytes_from(p, n);
    returned();
    __CPROVER_assert(r.ptr == (u8 *)p && r.len == n, "the view is the pointer and the length");
}

void harness_bytes_empty(void)
{
    expect(0);
    const bytes_t r = bytes_empty();
    returned();
    __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL and 0");
}

void harness_cbytes_from(void)
{
    void *p;
    usize n;
    expect(any_pointer_and_length(bytes_object(), OBJ, 1u, &p, &n));
    const cbytes_t r = cbytes_from(p, n);
    returned();
    __CPROVER_assert(r.ptr == (const u8 *)p && r.len == n, "the view is the pointer and the length");
}

void harness_cbytes_empty(void)
{
    expect(0);
    const cbytes_t r = cbytes_empty();
    returned();
    __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL and 0");
}

void harness_bytes_as_const(void)
{
    const bytes_t b = any_bytes_unread(bytes_object());
    expect(0);
    const cbytes_t r = bytes_as_const(b);
    returned();
    __CPROVER_assert(r.ptr == b.ptr && r.len == b.len, "the same bytes, read-only");
}

void harness_bytes_is_empty(void)
{
    /* No precondition: any pointer, any length. */
    const bytes_t b = { nondet_bool() ? NULL : bytes_object(), nondet_usize() };
    expect(0);
    const bool r = bytes_is_empty(b);
    returned();
    __CPROVER_assert(r == (b.len == 0u), "empty exactly when its length is 0");
}

void harness_bytes_at(void)
{
    const bytes_t b = any_bytes(bytes_object());
    const usize i = nondet_usize();
    expect(0);
    u8 *const r = bytes_at(b, i);
    returned();
    __CPROVER_assert(r == ((b.ptr != NULL && i < b.len) ? b.ptr + i : NULL),
                     "the byte's address in bounds, NULL out of them or for NULL");
}

void harness_bytes_equal(void)
{
    u8 *const obj = bytes_object();
    const bytes_t a = any_bytes(obj);
    const bytes_t b = any_bytes(nondet_bool() ? obj : bytes_object());
    expect(0);
    const bool r = bytes_equal(a, b);
    returned();
    __CPROVER_assert(r == (a.len == b.len && same(a.ptr, b.ptr, a.len)),
                     "equal exactly when the lengths and the bytes are, two empty views wherever they point");
}

void harness_bytes_slice(void)
{
    const bytes_t b = any_bytes(bytes_object());
    const usize start = nondet_usize();
    const usize end = nondet_usize();
    expect(0);
    const bytes_t r = bytes_slice(b, start, end);
    returned();
    if (b.ptr == NULL || start >= b.len || start >= end) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL, start past the view, or start not before end");
    } else {
        __CPROVER_assert(r.ptr == b.ptr + start && r.len == min_of(end, b.len) - start,
                         "[start, end), end clamped to the length");
    }
}

void harness_bytes_take(void)
{
    const bytes_t b = any_bytes(bytes_object());
    const usize n = nondet_usize();
    expect(0);
    const bytes_t r = bytes_take(b, n);
    returned();
    __CPROVER_assert(r.len == min_of(n, b.len) && (r.len == 0u || r.ptr == b.ptr) && (r.ptr != NULL || r.len == 0u),
                     "the first min(n, len) bytes, a view");
}

void harness_bytes_skip(void)
{
    const bytes_t b = any_bytes(bytes_object());
    const usize n = nondet_usize();
    expect(0);
    const bytes_t r = bytes_skip(b, n);
    returned();
    if (n >= b.len) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty when n is not below the length");
    } else {
        __CPROVER_assert(r.ptr == b.ptr + n && r.len == b.len - n, "the bytes [n, len)");
    }
}

/* ── cbytes_t, its queries and slicing (VERIFY-400) ──────────────────── */

void harness_cbytes_is_empty(void)
{
    /* No precondition: any pointer, any length. */
    const cbytes_t b = { nondet_bool() ? NULL : bytes_object(), nondet_usize() };
    expect(0);
    const bool r = cbytes_is_empty(b);
    returned();
    __CPROVER_assert(r == (b.len == 0u), "empty exactly when its length is 0");
}

void harness_cbytes_at(void)
{
    const cbytes_t b = any_cbytes(bytes_object());
    const usize i = nondet_usize();
    expect(0);
    const u8 *const r = cbytes_at(b, i);
    returned();
    __CPROVER_assert(r == ((b.ptr != NULL && i < b.len) ? b.ptr + i : NULL),
                     "the byte's address in bounds, NULL out of them or for NULL");
}

void harness_cbytes_slice(void)
{
    const cbytes_t b = any_cbytes(bytes_object());
    const usize start = nondet_usize();
    const usize end = nondet_usize();
    expect(0);
    const cbytes_t r = cbytes_slice(b, start, end);
    returned();
    if (b.ptr == NULL || start >= b.len || start >= end) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL, start past the view, or start not before end");
    } else {
        __CPROVER_assert(r.ptr == b.ptr + start && r.len == min_of(end, b.len) - start,
                         "[start, end), end clamped to the length");
    }
}

void harness_cbytes_take(void)
{
    const cbytes_t b = any_cbytes(bytes_object());
    const usize n = nondet_usize();
    expect(0);
    const cbytes_t r = cbytes_take(b, n);
    returned();
    __CPROVER_assert(r.len == min_of(n, b.len) && (r.len == 0u || r.ptr == b.ptr) && (r.ptr != NULL || r.len == 0u),
                     "the first min(n, len) bytes, a view");
}

void harness_cbytes_skip(void)
{
    const cbytes_t b = any_cbytes(bytes_object());
    const usize n = nondet_usize();
    expect(0);
    const cbytes_t r = cbytes_skip(b, n);
    returned();
    if (n >= b.len) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty when n is not below the length");
    } else {
        __CPROVER_assert(r.ptr == b.ptr + n && r.len == b.len - n, "the bytes [n, len)");
    }
}

/* ── str_t ───────────────────────────────────────────────────────────── */

void harness_str_from(void)
{
    void *p;
    usize n;
    expect(any_pointer_and_length(chars_object(), OBJ, 1u, &p, &n));
    const str_t r = str_from(p, n);
    returned();
    __CPROVER_assert(r.ptr == (const char *)p && r.len == n, "the view is the pointer and the length");
}

void harness_str_from_cstr(void)
{
    /* NULL, or a string in the object: a NUL at some index at or after it. */
    char *const obj = chars_object();
    usize at, nul;
    any_range(OBJ, &at, &nul);
    __CPROVER_assume(at < OBJ);
    nul = at + (nul % (OBJ - at));
    obj[nul] = '\0';
    const char *const cstr = nondet_bool() ? NULL : obj + at;
    expect(0);
    const str_t r = str_from_cstr(cstr);
    returned();
    if (cstr == NULL) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty for NULL");
    } else {
        usize k = 0u;
        while (cstr[k] != '\0') {
            k++;
        }
        __CPROVER_assert(r.ptr == cstr && r.len == k, "the characters before the first NUL");
    }
}

void harness_str_empty(void)
{
    expect(0);
    const str_t r = str_empty();
    returned();
    __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL and 0");
}

void harness_str_is_empty(void)
{
    const str_t s = { nondet_bool() ? NULL : chars_object(), nondet_usize() };
    expect(0);
    const bool r = str_is_empty(s);
    returned();
    __CPROVER_assert(r == (s.len == 0u), "empty exactly when its length is 0");
}

void harness_str_equal(void)
{
    char *const obj = chars_object();
    const str_t a = any_str(obj);
    const str_t b = any_str(nondet_bool() ? obj : chars_object());
    expect(0);
    const bool r = str_equal(a, b);
    returned();
    __CPROVER_assert(r == (a.len == b.len && same(a.ptr, b.ptr, a.len)),
                     "equal exactly when the lengths and the characters are, two empty views wherever they point");
}

void harness_str_starts_with(void)
{
    char *const obj = chars_object();
    const str_t s = any_str(obj);
    const str_t prefix = any_str(nondet_bool() ? obj : chars_object());
    expect(0);
    const bool r = str_starts_with(s, prefix);
    returned();
    __CPROVER_assert(r == (prefix.len <= s.len && same(s.ptr, prefix.ptr, prefix.len)),
                     "begins with the prefix exactly when it is no longer and its characters are the first");
}

void harness_str_ends_with(void)
{
    char *const obj = chars_object();
    const str_t s = any_str(obj);
    const str_t suffix = any_str(nondet_bool() ? obj : chars_object());
    expect(0);
    const bool r = str_ends_with(s, suffix);
    returned();
    __CPROVER_assert(r == (suffix.len == 0u
                           || (suffix.len <= s.len && same(s.ptr + (s.len - suffix.len), suffix.ptr, suffix.len))),
                     "ends with the suffix exactly when it is no longer and its characters are the last");
}

void harness_str_slice(void)
{
    const str_t s = any_str(chars_object());
    const usize start = nondet_usize();
    const usize end = nondet_usize();
    expect(0);
    const str_t r = str_slice(s, start, end);
    returned();
    if (s.ptr == NULL || start >= s.len || start >= end) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL, start past the view, or start not before end");
    } else {
        __CPROVER_assert(r.ptr == s.ptr + start && r.len == min_of(end, s.len) - start,
                         "[start, end), end clamped to the length");
    }
}

void harness_str_take(void)
{
    const str_t s = any_str(chars_object());
    const usize n = nondet_usize();
    expect(0);
    const str_t r = str_take(s, n);
    returned();
    __CPROVER_assert(r.len == min_of(n, s.len) && (r.len == 0u || r.ptr == s.ptr) && (r.ptr != NULL || r.len == 0u),
                     "the first min(n, len) characters, a view");
}

void harness_str_skip(void)
{
    const str_t s = any_str(chars_object());
    const usize n = nondet_usize();
    expect(0);
    const str_t r = str_skip(s, n);
    returned();
    if (n >= s.len) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty when n is not below the length");
    } else {
        __CPROVER_assert(r.ptr == s.ptr + n && r.len == s.len - n, "the characters [n, len)");
    }
}

void harness_str_as_bytes(void)
{
    const str_t s = { nondet_bool() ? NULL : chars_object(), nondet_usize() };
    __CPROVER_assume(s.ptr != NULL || s.len == 0u);
    expect(0);
    const cbytes_t r = str_as_bytes(s);
    returned();
    __CPROVER_assert(r.ptr == (const u8 *)s.ptr && r.len == s.len, "the same memory, its length in bytes");
}

/* ── DEFINE_SLICE(elem) ──────────────────────────────────────────────── */

void harness_slice_elem_from(void)
{
    void *p;
    usize n;
    expect(any_pointer_and_length(elems_object(), ELEMS, sizeof(elem), &p, &n));
    const slice_elem r = slice_elem_from(p, n);
    returned();
    __CPROVER_assert(r.ptr == (elem *)p && r.len == n, "the view is the pointer and the length");
}

void harness_slice_elem_empty(void)
{
    expect(0);
    const slice_elem r = slice_elem_empty();
    returned();
    __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL and 0");
}

void harness_slice_elem_len(void)
{
    const slice_elem s = { nondet_bool() ? NULL : elems_object(), nondet_usize() };
    expect(0);
    const usize r = slice_elem_len(s);
    returned();
    __CPROVER_assert(r == s.len, "its length");
}

void harness_slice_elem_is_empty(void)
{
    const slice_elem s = { nondet_bool() ? NULL : elems_object(), nondet_usize() };
    expect(0);
    const bool r = slice_elem_is_empty(s);
    returned();
    __CPROVER_assert(r == (s.len == 0u), "empty exactly when its length is 0");
}

void harness_slice_elem_get(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize i = nondet_usize();
    elem out_, was;
    __CPROVER_assume(same(&out_, &was, sizeof(elem)));
    elem *const out = nondet_bool() ? NULL : &out_;
    expect(0);
    const bool r = slice_elem_get(s, i, out);
    returned();
    const _Bool in = s.ptr != NULL && out != NULL && i < s.len;
    __CPROVER_assert(r == in, "found exactly in bounds, with somewhere to copy it");
    __CPROVER_assert(in ? same(out, &s.ptr[i], sizeof(elem)) : same(&out_, &was, sizeof(elem)),
                     "the element copied, or nothing written out of bounds");
}

void harness_slice_elem_get_unchecked(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize i = nondet_usize();
    const _Bool in = s.ptr != NULL && i < s.len;
    if (!ENSURES) {
        __CPROVER_assume(in);
    }
    expect(!in);
    const elem r = slice_elem_get_unchecked(s, i);
    returned();
    __CPROVER_assert(same(&r, &s.ptr[i], sizeof(elem)), "the element at i");
}

void harness_slice_elem_at(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize i = nondet_usize();
    expect(0);
    elem *const r = slice_elem_at(s, i);
    returned();
    __CPROVER_assert(r == ((s.ptr != NULL && i < s.len) ? s.ptr + i : NULL),
                     "the element's address in bounds, NULL out of them or for NULL");
}

void harness_slice_elem_first(void)
{
    const slice_elem s = any_slice(elems_object());
    expect(0);
    elem *const r = slice_elem_first(s);
    returned();
    __CPROVER_assert(r == ((s.ptr != NULL && s.len > 0u) ? s.ptr : NULL), "the first element's address, NULL if empty");
}

void harness_slice_elem_last(void)
{
    const slice_elem s = any_slice(elems_object());
    expect(0);
    elem *const r = slice_elem_last(s);
    returned();
    __CPROVER_assert(r == ((s.ptr != NULL && s.len > 0u) ? s.ptr + (s.len - 1u) : NULL),
                     "the last element's address, NULL if empty");
}

void harness_slice_elem_slice(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize start = nondet_usize();
    const usize end = nondet_usize();
    expect(0);
    const slice_elem r = slice_elem_slice(s, start, end);
    returned();
    if (s.ptr == NULL || start >= s.len || start >= end) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty: NULL, start past the view, or start not before end");
    } else {
        __CPROVER_assert(r.ptr == s.ptr + start && r.len == min_of(end, s.len) - start,
                         "[start, end), end clamped to the length");
    }
}

void harness_slice_elem_take(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize n = nondet_usize();
    expect(0);
    const slice_elem r = slice_elem_take(s, n);
    returned();
    __CPROVER_assert(r.len == min_of(n, s.len) && (r.len == 0u || r.ptr == s.ptr) && (r.ptr != NULL || r.len == 0u),
                     "the first min(n, len) elements, a view");
}

void harness_slice_elem_skip(void)
{
    const slice_elem s = any_slice(elems_object());
    const usize n = nondet_usize();
    expect(0);
    const slice_elem r = slice_elem_skip(s, n);
    returned();
    if (n >= s.len) {
        __CPROVER_assert(r.ptr == NULL && r.len == 0u, "empty when n is not below the length");
    } else {
        __CPROVER_assert(r.ptr == s.ptr + n && r.len == s.len - n, "the elements [n, len)");
    }
}

/* A view slice_elem_as_bytes and slice_elem_as_cbytes accept: NULL and 0,
 * or a pointer into the object with any length whose bytes SIZE_MAX
 * counts. */
static slice_elem any_slice_counted(void)
{
    const slice_elem s = { nondet_bool() ? NULL : elems_object(), nondet_usize() };
    __CPROVER_assume(s.ptr != NULL || s.len == 0u);
    __CPROVER_assume((u128)s.len * sizeof(elem) <= SIZE_MAX);
    return s;
}

void harness_slice_elem_as_bytes(void)
{
    const slice_elem s = any_slice_counted();
    expect(0);
    const bytes_t r = slice_elem_as_bytes(s);
    returned();
    __CPROVER_assert(r.ptr == (u8 *)s.ptr && (u128)r.len == (u128)s.len * sizeof(elem),
                     "its elements' bytes, sizeof(elem) each");
}

void harness_slice_elem_as_cbytes(void)
{
    const slice_elem s = any_slice_counted();
    expect(0);
    const cbytes_t r = slice_elem_as_cbytes(s);
    returned();
    __CPROVER_assert(r.ptr == (const u8 *)s.ptr && (u128)r.len == (u128)s.len * sizeof(elem),
                     "its elements' bytes, sizeof(elem) each, read-only");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const bytes_t b = any_bytes(bytes_object());
    const usize n = nondet_usize();
    expect(0);
    const bytes_t r = bytes_take(b, n);
    returned();
    __CPROVER_assert(r.len == b.len, "false: bytes_take keeps every byte");
}
