/* dynstring.c -- the growing string's functions under CBMC, each against what
 * dynstring.h says it does (tools/cbmc/cbmc.py, VERIFY-387), as dynvec.c does
 * the growing vector's. One harness a function, harness_<function>.
 *
 * A string is NULL, or empty with no buffer, or one that malloc gave, of four
 * bytes at most. Each capacity and length, and each length of the text given,
 * is taken in turn, so that every block has a size that CBMC knows (dynvec.c
 * says why); the characters are any but zero, which would end a text before its
 * length. The text given may be NULL, one of its own, or the string's own from
 * any place on, which the appends allow (VERIFY-053, VERIFY-385).
 *
 * What each does is stated here, from dynstring.h's words, not its code: an
 * append that succeeds leaves the text that was there and the new one after
 * it, with a '\0'; one that fails leaves the string as it was; a string grown
 * has room for what was asked, or more. After every call the string is freed:
 * nothing is left allocated, and nothing is freed twice, nor read after.
 *
 * vsnprintf is the harness's: it gives a text, read as it writes, as "%s"
 * does, so that a text that the writing itself destroys comes out wrong here
 * too; or a negative number, its error.
 *
 * DYNSTRING_INITIAL_CAPACITY is 4 here, for small blocks. Three paths, as
 * dynvec.c's: "default", "no_require" (CANON_NO_REQUIRE) and "debug"
 * (CANON_LIFETIME_DEBUG), where a string has a lifetime: open until it is
 * freed, with an ID that changes when its text moves. malloc and realloc fail
 * as they may (--malloc-may-fail --malloc-fail-null). The control: a false
 * claim, which CBMC must refute on each path.
 */
#define CANON_CONTRACT_IMPL
#define DYNSTRING_INITIAL_CAPACITY ((usize)4)
#include "data/convenience/dynstring.h"

#include <stdarg.h>
#include <stdlib.h>

usize nondet_usize(void);
char nondet_char(void);
_Bool nondet_bool(void);

/* ── The handler, as in vec.c ────────────────────────────────────────── */

static _Bool broken;

static void contract_fails(const char *file, int line, const char *func, const char *expr,
                           const char *msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(broken, "a contract the string reaches fails only where its precondition is broken");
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

/* ── Strings ─────────────────────────────────────────────────────────── */

#define CAP ((usize)4)         /* a string's capacity, at most */

static DynString the_s;

struct a_str {
    usize cap, len;
    char old[CAP];
    const char *at;            /* its buffer before the call */
#ifdef CANON_LIFETIME_DEBUG
    region_id_t id;            /* and its lifetime's ID */
#endif
};

#define EACH_STR(cap, len)                                                    \
    for (usize cap = 0u; cap <= CAP; cap++)                                   \
        for (usize len = 0u; len == 0u || len < cap; len++)

static char any_char(void)
{
    const char c = nondet_char();
    __CPROVER_assume(c != '\0');
    return c;
}

static void str_of(struct a_str *a, usize cap, usize len)
{
    the_s = dynstring_init();
    if (cap != 0u) {
        the_s.data = malloc(cap);
        __CPROVER_assume(the_s.data != NULL);
        the_s.cap = cap;
        the_s.len = len;
        the_s.data[len] = '\0';
    }
    for (usize q = 0u; q < len; q++) {
        const char c = any_char();
        the_s.data[q] = c;
        a->old[q] = c;
    }
    a->cap = cap;
    a->len = len;
    a->at = the_s.data;
#ifdef CANON_LIFETIME_DEBUG
    a->id = the_s.lt.id;
#endif
}

/* Its lifetime after a call, in a build that gives it one: open, with another
 * ID exactly where the text has moved. */
static void lives(const struct a_str *a)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_s.lt.open && (the_s.lt.id == a->id) == (the_s.data == a->at),
                     "open, with another ID exactly where the text has moved");
#else
    (void)a;
#endif
}

/* A string just made: open, and its ID one that no borrow of nothing has. */
static void born(void)
{
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(the_s.lt.open && the_s.lt.id != REGION_ID_STATIC, "open, with an ID");
#endif
}

/* It holds the first n characters it held, then the m of more, then a '\0'. */
static void holds(const struct a_str *a, usize n, const char *more, usize m)
{
    __CPROVER_assert(the_s.len == n + m && the_s.len < the_s.cap, "its length, below its capacity");
    __CPROVER_assert(__CPROVER_OBJECT_SIZE(the_s.data) == the_s.cap && __CPROVER_POINTER_OFFSET(the_s.data) == 0,
                     "its buffer is a block of its own, of that capacity");
    for (usize q = 0u; q < n; q++) {
        __CPROVER_assert(the_s.data[q] == a->old[q], "the text there before as it was");
    }
    for (usize q = 0u; q < m; q++) {
        __CPROVER_assert(the_s.data[n + q] == more[q], "the new text after it, though it was its own");
    }
    __CPROVER_assert(the_s.data[n + m] == '\0', "a '\\0' after both");
}

/* The same buffer, length, capacity and text as before the call. */
static void in_place(const struct a_str *a)
{
    __CPROVER_assert(the_s.data == a->at && the_s.len == a->len && the_s.cap == a->cap, "the string is as it was");
    if (a->cap != 0u) { holds(a, a->len, NULL, 0u); }
}

/* All as before the call, its lifetime too. */
static void untouched(const struct a_str *a)
{
    in_place(a);
    lives(a);
}

/* Freed, whatever the call left. */
static void freed(void)
{
    dynstring_free(&the_s);
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "nothing is left allocated");
}

/* The text given: another's of n characters, or its own from `at` on. */
#define TEXT ((usize)3)
static char other[TEXT + 1u];
static char want[TEXT + CAP];      /* its characters, before the call */

static const char *text_of(const struct a_str *a, _Bool own, usize at, usize n)
{
    for (usize q = 0u; q < n; q++) {
        if (!own) { other[q] = any_char(); }
        want[q] = own ? a->old[at + q] : other[q];
    }
    if (!own) { other[n] = '\0'; }
    return own ? the_s.data + at : other;
}

/* one(capacity, length, own, at, n) for each string and each text. */
#define EACH_TEXT(one)                                                              \
    EACH_STR(cap, len) {                                                            \
        for (usize n = 0u; n <= TEXT; n++) {                                        \
            if (nondet_bool()) { one(cap, len, 0, 0u, n); return; }                 \
        }                                                                           \
        for (usize at = 0u; cap != 0u && at <= len; at++) {                         \
            if (nondet_bool()) { one(cap, len, 1, at, len - at); return; }          \
        }                                                                           \
    }

/* ── Its lifetime ────────────────────────────────────────────────────── */

/* The three do nothing but in a build with CANON_LIFETIME_DEBUG. */
static void stamped(const struct a_str *a, _Bool another, _Bool open)
{
    in_place(a);
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert((the_s.lt.id != a->id) == another && the_s.lt.id != REGION_ID_STATIC,
                     "another ID, or the one it had");
    __CPROVER_assert(the_s.lt.open == open, "open, or closed");
#else
    (void)another; (void)open;
#endif
}

void harness_dynstring_lifetime_open_(void)
{
    struct a_str a;
    str_of(&a, 2u, 1u);
    expect(0);
    dynstring_lifetime_open_(&the_s);
    returned();
    stamped(&a, 1, 1);
}

void harness_dynstring_lifetime_restamp_(void)
{
    struct a_str a;
    str_of(&a, 2u, 1u);
    expect(0);
    dynstring_lifetime_restamp_(&the_s);
    returned();
    stamped(&a, 1, 1);
}

void harness_dynstring_lifetime_close_(void)
{
    struct a_str a;
    str_of(&a, 2u, 1u);
    expect(0);
    dynstring_lifetime_close_(&the_s);
    returned();
    stamped(&a, 0, 0);
}

/* ── Making and asking ───────────────────────────────────────────────── */

void harness_dynstring_init(void)
{
    expect(0);
    the_s = dynstring_init();
    returned();
    __CPROVER_assert(the_s.data == NULL && the_s.len == 0u && the_s.cap == 0u, "empty, with no buffer");
    born();
    freed();
}

void harness_dynstring_with_capacity(void)
{
    const usize cap = nondet_usize();
    expect(0);
    the_s = dynstring_with_capacity(cap);
    returned();
    __CPROVER_assert(the_s.len == 0u && (the_s.cap == cap || the_s.cap == 0u), "empty, with that room, or none");
    __CPROVER_assert((the_s.data == NULL) == (the_s.cap == 0u), "a buffer exactly where there is a capacity");
    __CPROVER_assert(the_s.data == NULL || the_s.data[0] == '\0', "that holds the empty text");
    born();
    freed();
}

static void from_one(usize n)
{
    struct a_str a;
    const char *text = text_of(&a, 0, 0u, n);
    expect(0);
    the_s = dynstring_from(text);
    returned();
    if (the_s.data == NULL) {
        __CPROVER_assert(the_s.len == 0u && the_s.cap == 0u, "empty, with no buffer, where there is no memory");
    } else {
        holds(&a, 0u, want, n);
    }
    born();
    freed();
}

void harness_dynstring_from(void)
{
    for (usize n = 0u; n <= TEXT; n++) {
        if (nondet_bool()) { from_one(n); return; }
    }
    expect(0);
    the_s = dynstring_from(NULL);
    returned();
    __CPROVER_assert(the_s.data == NULL && the_s.len == 0u && the_s.cap == 0u, "empty, with no buffer, for NULL");
}

/* The four that only ask, on each string, which they leave as it was. */
static void ask_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    const usize n = dynstring_len(&the_s), c = dynstring_capacity(&the_s);
    const _Bool e = dynstring_is_empty(&the_s);
    const char *text = dynstring_str(&the_s);
    returned();
    __CPROVER_assert(n == len, "its length");
    __CPROVER_assert(c == cap, "its capacity");
    __CPROVER_assert(e == (len == 0u), "empty where it holds no character");
    __CPROVER_assert(cap != 0u ? text == the_s.data : text[0] == '\0', "its text, \"\" where it has no buffer");
    untouched(&a);
    freed();
}

void harness_dynstring_len(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { ask_one(cap, len); return; }
    }
    __CPROVER_assert(dynstring_len(NULL) == 0u, "0 for NULL");
}

void harness_dynstring_capacity(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { ask_one(cap, len); return; }
    }
    __CPROVER_assert(dynstring_capacity(NULL) == 0u, "0 for NULL");
}

void harness_dynstring_is_empty(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { ask_one(cap, len); return; }
    }
    __CPROVER_assert(dynstring_is_empty(NULL), "true for NULL");
}

void harness_dynstring_str(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { ask_one(cap, len); return; }
    }
    __CPROVER_assert(dynstring_str(NULL)[0] == '\0', "\"\" for NULL");
}

static void to_cstr_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    char *copy = dynstring_to_cstr(&the_s);
    returned();
    if (copy != NULL) {
        __CPROVER_assert(__CPROVER_OBJECT_SIZE(copy) == len + 1u && !__CPROVER_same_object(copy, the_s.data),
                         "a block of its own, of that length and a '\\0'");
        for (usize q = 0u; q < len; q++) {
            __CPROVER_assert(copy[q] == a.old[q], "the same text");
        }
        __CPROVER_assert(copy[len] == '\0', "and its '\\0'");
    }
    untouched(&a);
    free(copy);
    freed();
}

void harness_dynstring_to_cstr(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { to_cstr_one(cap, len); return; }
    }
    expect(0);
    char *copy = dynstring_to_cstr(NULL);
    returned();
    __CPROVER_assert(copy == NULL || copy[0] == '\0', "the empty text for NULL");
    free(copy);
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "nothing is left allocated");
}

/* ── Room ────────────────────────────────────────────────────────────── */

void harness_dynstring_next_cap_(void)
{
    const DynString s = { .data = NULL, .len = 0u, .cap = nondet_usize() };
    const usize min_cap = nondet_usize();
    expect(0);
    const usize c = dynstring_next_cap_(&s, min_cap);
    returned();
    const usize more = s.cap == 0u ? DYNSTRING_INITIAL_CAPACITY
                     : s.cap <= CANON_USIZE_MAX / DYNSTRING_GROWTH_FACTOR ? s.cap * DYNSTRING_GROWTH_FACTOR : 0u;
    __CPROVER_assert(c == (more > min_cap ? more : min_cap),
                     "twice the capacity, or the first one, where that is enough, else what is asked");
}

#define ASKED ((usize)10)      /* the capacity asked for, at most */

static void grow_detached_one(usize cap, usize len, usize min_cap)
{
    struct a_str a;
    char *old = other;
    str_of(&a, cap, len);
    expect(0);
    const _Bool r = dynstring_grow_detached_(&the_s, min_cap, &old);
    returned();
    if (!r || min_cap <= cap) {
        __CPROVER_assert(r == (min_cap <= cap) && old == NULL, "nothing done where there was room, or no memory");
        untouched(&a);
    } else {
        __CPROVER_assert(the_s.cap >= min_cap, "room for what was asked");
        holds(&a, len, NULL, 0u);
        lives(&a);
        __CPROVER_assert(old == a.at, "the old block, for the caller to free");
        for (usize q = 0u; q < len; q++) {
            __CPROVER_assert(old[q] == a.old[q], "its text still there");
        }
        free(old);
    }
    freed();
}

void harness_dynstring_grow_detached_(void)
{
    EACH_STR(cap, len) {
        for (usize min_cap = 0u; min_cap <= ASKED; min_cap++) {
            if (nondet_bool()) { grow_detached_one(cap, len, min_cap); return; }
        }
    }
}

/* What ensure_capacity and reserve promise, alike. */
static void roomy(const struct a_str *a, _Bool r, usize min_cap)
{
    if (r) {
        __CPROVER_assert(the_s.cap >= min_cap, "room for what was asked");
        __CPROVER_assert(min_cap > a->cap || the_s.data == a->at, "not moved where there was room");
        if (the_s.cap != 0u) { holds(a, a->len, NULL, 0u); }
        lives(a);
    } else {
        __CPROVER_assert(min_cap > a->cap, "no failure where there was room");
        untouched(a);
    }
    freed();
}

static void ensure_one(usize cap, usize len, usize min_cap)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    const _Bool r = dynstring_ensure_capacity(&the_s, min_cap);
    returned();
    roomy(&a, r, min_cap);
}

void harness_dynstring_ensure_capacity(void)
{
    EACH_STR(cap, len) {
        for (usize min_cap = 0u; min_cap <= ASKED; min_cap++) {
            if (nondet_bool()) { ensure_one(cap, len, min_cap); return; }
        }
    }
#ifndef CANON_NO_REQUIRE
    expect(1);
#endif
    __CPROVER_assert(!dynstring_ensure_capacity(NULL, 1u), "false for NULL");
    returned();
}

static void reserve_one(usize cap, usize len, usize min_cap)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    const _Bool r = dynstring_reserve(&the_s, min_cap);
    returned();
    roomy(&a, r, min_cap);
}

void harness_dynstring_reserve(void)
{
    EACH_STR(cap, len) {
        for (usize min_cap = 0u; min_cap <= ASKED; min_cap++) {
            if (nondet_bool()) { reserve_one(cap, len, min_cap); return; }
        }
    }
    expect(0);
    __CPROVER_assert(!dynstring_reserve(NULL, 1u), "false for NULL");
}

static void shrink_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    const _Bool r = dynstring_shrink_to_fit(&the_s);
    returned();
    if (r && len == 0u) {
        __CPROVER_assert(the_s.data == NULL && the_s.len == 0u && the_s.cap == 0u, "no buffer for the empty text");
        lives(&a);
    } else if (r) {
        __CPROVER_assert(the_s.cap == len + 1u, "no room but for its text and the '\\0'");
        holds(&a, len, NULL, 0u);
#ifdef CANON_LIFETIME_DEBUG
        __CPROVER_assert(the_s.lt.open && (the_s.lt.id == a.id) == (cap == len + 1u),
                         "and another ID, moved or not, where there was more");
#endif
    } else {
        __CPROVER_assert(len != 0u && cap != len + 1u, "no failure where nothing is to be done");
        untouched(&a);
    }
    freed();
}

void harness_dynstring_shrink_to_fit(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { shrink_one(cap, len); return; }
    }
    expect(0);
    __CPROVER_assert(dynstring_shrink_to_fit(NULL), "true for NULL");
}

/* ── Appending ───────────────────────────────────────────────────────── */

/* The string after an append of the n characters of want. */
static void appended(const struct a_str *a, _Bool r, usize n, usize room)
{
    if (!r) {
        __CPROVER_assert(a->len + n + room > a->cap, "no failure where there was room");
        untouched(a);
    } else if (n == 0u && the_s.data == a->at) {
        untouched(a);                                  /* nothing to append */
    } else {
        holds(a, a->len, want, n);
        lives(a);
    }
    freed();
}

static void append_one(usize cap, usize len, _Bool own, usize at, usize n)
{
    struct a_str a;
    str_of(&a, cap, len);
    const char *text = text_of(&a, own, at, n);
    expect(0);
    const _Bool r = dynstring_append(&the_s, text);
    returned();
    __CPROVER_assert(n != 0u || r, "an empty text needs no room");
    appended(&a, r, n, 1u);
}

void harness_dynstring_append(void)
{
    struct a_str a;
    EACH_TEXT(append_one)
    str_of(&a, 2u, 1u);
    expect(0);
    __CPROVER_assert(!dynstring_append(NULL, "x"), "false for NULL");
    __CPROVER_assert(dynstring_append(&the_s, NULL), "true for a NULL text, and nothing done");
    returned();
    untouched(&a);
    freed();
}

/* As append, of the first k characters at most: one fewer than the text has,
 * or one more. */
static void append_n_one(usize cap, usize len, _Bool own, usize at, usize n, usize k)
{
    struct a_str a;
    str_of(&a, cap, len);
    const char *text = text_of(&a, own, at, n);
    const usize m = k < n ? k : n;
    expect(0);
    const _Bool r = dynstring_append_n(&the_s, text, k);
    returned();
    __CPROVER_assert(m != 0u || r, "an empty text needs no room");
    appended(&a, r, m, 1u);
}

static void append_n_some(usize cap, usize len, _Bool own, usize at, usize n)
{
    if (cap == 1u || cap == 3u) { __CPROVER_assume(0); }   /* fewer, for the memory they take */
    if (n != 0u && nondet_bool()) {
        append_n_one(cap, len, own, at, n, n - 1u);
    } else {
        append_n_one(cap, len, own, at, n, n + 1u);
    }
}

void harness_dynstring_append_n(void)
{
    struct a_str a;
    EACH_TEXT(append_n_some)
    str_of(&a, 2u, 1u);
    expect(0);
    __CPROVER_assert(!dynstring_append_n(NULL, "x", nondet_usize()), "false for NULL");
    __CPROVER_assert(dynstring_append_n(&the_s, NULL, nondet_usize()), "true for a NULL text, and nothing done");
    returned();
    untouched(&a);
    freed();
}

static void append_char_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    want[0] = nondet_char();
    expect(0);
    const _Bool r = dynstring_append_char(&the_s, want[0]);
    returned();
    appended(&a, r, 1u, 1u);
}

void harness_dynstring_append_char(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { append_char_one(cap, len); return; }
    }
    expect(0);
    __CPROVER_assert(!dynstring_append_char(NULL, 'x'), "false for NULL");
}

/* The formatted text: n characters read from printed as they are written, or
 * an error. */
static const char *printed;
static int printed_len;

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args)
{
    (void)fmt; (void)args;
    if (printed_len < 0) { return -1; }
    if (size != 0u) {
        usize q = 0u;
        for (; q < (usize)printed_len && q + 1u < size; q++) { buf[q] = printed[q]; }
        buf[q] = '\0';
    }
    return printed_len;
}

static void append_fmt_one(usize cap, usize len, _Bool own, usize at, usize n)
{
    struct a_str a;
    str_of(&a, cap, len);
    printed = text_of(&a, own, at, n);
    printed_len = (int)n;
    expect(0);
    const _Bool r = dynstring_append_fmt(&the_s, "%s", printed);
    returned();
    appended(&a, r, n, 2u);
}

void harness_dynstring_append_fmt(void)
{
    struct a_str a;
    EACH_TEXT(append_fmt_one)
    str_of(&a, 2u, 1u);
    printed_len = -1;
    expect(0);
    __CPROVER_assert(!dynstring_append_fmt(NULL, "%s", "x"), "false for NULL");
    __CPROVER_assert(!dynstring_append_fmt(&the_s, "%s", "x"), "and where the format fails");
    returned();
    untouched(&a);
    freed();
}

/* ── Taking away ─────────────────────────────────────────────────────── */

static void clear_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    dynstring_clear(&the_s);
    returned();
    a.len = 0u;
    untouched(&a);                                     /* the empty text, in the same buffer */
    freed();
}

void harness_dynstring_clear(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { clear_one(cap, len); return; }
    }
    expect(0);
    dynstring_clear(NULL);                             /* nothing done */
    returned();
}

static void truncate_one(usize cap, usize len, usize new_len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    dynstring_truncate(&the_s, new_len);
    returned();
    if (new_len < len) { a.len = new_len; }
    untouched(&a);                                     /* its first characters, in the same buffer */
    freed();
}

void harness_dynstring_truncate(void)
{
    EACH_STR(cap, len) {
        for (usize new_len = 0u; new_len <= CAP; new_len++) {
            if (nondet_bool()) { truncate_one(cap, len, new_len); return; }
        }
    }
    expect(0);
    dynstring_truncate(NULL, 0u);                      /* nothing done */
    returned();
}

static void free_one(usize cap, usize len)
{
    struct a_str a;
    str_of(&a, cap, len);
    expect(0);
    dynstring_free(&the_s);
    returned();
    __CPROVER_assert(the_s.data == NULL && the_s.len == 0u && the_s.cap == 0u, "empty, with no buffer");
#ifdef CANON_LIFETIME_DEBUG
    __CPROVER_assert(!the_s.lt.open, "its lifetime closed");
#endif
    __CPROVER_assert(__CPROVER_memory_leak == NULL, "its buffer freed");
    dynstring_free(&the_s);                            /* a second one does nothing */
}

void harness_dynstring_free(void)
{
    EACH_STR(cap, len) {
        if (nondet_bool()) { free_one(cap, len); return; }
    }
    expect(0);
    dynstring_free(NULL);                              /* nothing done */
    returned();
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    struct a_str a;
    str_of(&a, 2u, 1u);
    expect(0);
    (void)dynstring_append(&the_s, "x");
    returned();
    __CPROVER_assert(the_s.data == a.at, "false: an append never moves the string");
}
