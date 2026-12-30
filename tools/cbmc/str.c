/* str.c -- util/str/str.h's functions under CBMC, each against what the header
 * says, for every string of up to MOST characters (tools/cbmc/cbmc.py,
 * VERIFY-389).
 *
 * One harness a function, harness_<function>. A string's characters are any but
 * zero, its length any up to MOST, in a buffer that ends with its terminator,
 * so that a read past it is one past the buffer; or NULL, where the header takes
 * that. An allocation succeeds or not. A place in a string or a buffer is itself
 * nondeterministic: CBMC proves the claim at each one.
 *
 * control_false_claim states something false of cstr_len, and must fail: a run
 * in which CBMC finds nothing wrong there means nothing.
 */
#include "util/str/str.h"

#define MOST 3u     /* characters in a string, at most */
#define ROOM 8u     /* bytes in a destination */

u32 nondet_u32(void);
u8 nondet_u8(void);
bool nondet_bool(void);

/* Any string, its length in *n: a buffer that its terminator ends. */
static const char* any_string(char* buf, usize* n)
{
    u32 k = nondet_u32();
    __CPROVER_assume(k <= MOST);
    for (u32 i = 0u; i < MOST; i++) {
        buf[i] = (char)nondet_u8();
        __CPROVER_assume(buf[i] != '\0');
    }
    buf[MOST] = '\0';
    *n = k;
    return buf + (MOST - k);
}

/* A place: any below n. */
static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

static void any_bytes(char* dest, char* was)
{
    for (u32 i = 0u; i < ROOM; i++)
        was[i] = dest[i] = (char)nondet_u8();
}

/* Below 0, 0 or above it, as a is before b, equal to it or after it, in the first n characters. */
static int order(const char* a, const char* b, usize n)
{
    for (usize i = 0u; i < n; i++) {
        unsigned char x = (unsigned char)a[i], y = (unsigned char)b[i];
        if (x != y) return x < y ? -1 : 1;
        if (x == 0u) return 0;
    }
    return 0;
}

static int sign(int x) { return (x > 0) - (x < 0); }

void harness_cstr_len(void)
{
    char x[MOST + 1u];
    usize n;
    const char* s = any_string(x, &n);
    __CPROVER_assert(cstr_len(s) == n, "the characters before the terminator");
    __CPROVER_assert(cstr_len(NULL) == 0u, "NULL has none");
}

void harness_cstr_overlap_(void)
{
    char x[ROOM], other[ROOM];
    usize i = any_place(ROOM), j = any_place(ROOM), np = any_place(ROOM - i) + 1u, nq = any_place(ROOM - j) + 1u;
    __CPROVER_assert(cstr_overlap_(x + i, np, x + j, nq) == (i < j + nq && j < i + np), "true exactly where they share a byte");
#ifndef CANON_HARNESS_NATIVE
    __CPROVER_assert(!cstr_overlap_(x + i, np, other + j, nq), "two objects share none");
#endif
}

void harness_cstr_compare(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m;
    const char *a = any_string(x, &n), *b = any_string(y, &m);
    __CPROVER_assert(sign(cstr_compare(a, b)) == order(a, b, MOST + 1u), "by the first character that differs, unsigned");
}

void harness_cstr_ncompare(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m, most = nondet_u32();
    const char *a = any_string(x, &n), *b = any_string(y, &m);
    __CPROVER_assert(sign(cstr_ncompare(a, b, most)) == order(a, b, most < MOST + 1u ? most : MOST + 1u), "the same, in the first n characters");
    __CPROVER_assert(cstr_ncompare(NULL, NULL, 0u) == 0, "of none, nothing is read");
}

void harness_cstr_alloc_copy(void)
{
    char x[MOST + 1u];
    usize n;
    const char* s = any_string(x, &n);
    option_charp r = cstr_alloc_copy(s);
    if (option_charp_is_some(r)) {
        char* copy = option_charp_unwrap(r);
        usize i = any_place(n + 1u);
        __CPROVER_assert(copy != s && copy[i] == s[i], "a string of its own, with the same characters");
        copy[i] = 'x';
        cstr_free(copy);
    }
    __CPROVER_assert(option_charp_is_none(cstr_alloc_copy(NULL)), "None for NULL");
}

void harness_cstr_alloc_concat(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m;
    const char *a = any_string(x, &n), *b = any_string(y, &m);
    option_charp r = cstr_alloc_concat(a, b);
    if (option_charp_is_some(r)) {
        char* both = option_charp_unwrap(r);
        usize i = any_place(n + m + 1u);
        __CPROVER_assert(both[i] == (i < n ? a[i] : b[i - n]), "a's characters, then b's and its terminator");
        cstr_free(both);
    }
}

void harness_cstr_alloc_sub(void)
{
    char x[MOST + 1u];
    usize n, start = nondet_u32(), len = nondet_bool() ? CANON_USIZE_MAX : (usize)nondet_u32();
    const char* s = any_string(x, &n);
    option_charp r = cstr_alloc_sub(s, start, len);
    if (start >= n)
        __CPROVER_assert(option_charp_is_none(r), "None from no character on");
    if (option_charp_is_some(r)) {
        char* part = option_charp_unwrap(r);
        usize k = len < n - start ? len : n - start, i = any_place(k + 1u);
        __CPROVER_assert(part[i] == (i < k ? s[start + i] : '\0'), "the characters from start, len of them or what there is");
        cstr_free(part);
    }
}

void harness_cstr_free(void)
{
    cstr_free(NULL);                    /* nothing to do: no check fails */
    char* s = (char*)mem_alloc(1u);
    cstr_free(s);                       /* nor here; a block kept is a leak */
}

void harness_cstr_copy_into(void)
{
    char x[MOST + 1u], dest[ROOM], was[ROOM];
    usize n, size = any_place(ROOM + 1u), i = any_place(ROOM);
    const char* s = any_string(x, &n);
    any_bytes(dest, was);
    bool ok = cstr_copy_into(dest, size, s);
    __CPROVER_assert(ok == (size > n), "copied where the string and its terminator fit");
    __CPROVER_assert(dest[i] == (ok && i <= n ? s[i] : was[i]), "the string, and nothing else written");
}

void harness_cstr_concat_into(void)
{
    char x[MOST + 1u], y[MOST + 1u], dest[ROOM], was[ROOM];
    usize n, m, size = any_place(ROOM + 1u), i = any_place(ROOM);
    const char *a = any_string(x, &n), *b = any_string(y, &m), *first = a;
    any_bytes(dest, was);
    if (nondet_bool()) {                /* b appended to what dest holds */
        for (usize k = 0u; k <= n; k++)
            was[k] = dest[k] = a[k];
        first = dest;
    }
    bool ok = cstr_concat_into(dest, size, first, b);
    __CPROVER_assert(ok == (size > n + m), "joined where both and a terminator fit");
    __CPROVER_assert(dest[i] == (!ok || i > n + m ? was[i] : i < n ? a[i] : b[i - n]), "a's characters, then b's, and nothing else written");
}

void harness_cstr_equal(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m;
    const char *a = nondet_bool() ? NULL : any_string(x, &n), *b = nondet_bool() ? NULL : any_string(y, &m);
    bool want = (a == NULL || b == NULL) ? a == b : order(a, b, MOST + 1u) == 0;
    __CPROVER_assert(cstr_equal(a, b) == want, "the same characters, or both NULL");
    __CPROVER_assert(cstr_equal(a, a), "each is equal to itself");
}

void harness_cstr_starts_with(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m, same = 0u;
    const char *s = any_string(x, &n), *prefix = any_string(y, &m);
    while (same < m && same < n && s[same] == prefix[same])
        same++;
    __CPROVER_assert(cstr_starts_with(s, prefix) == (same == m), "s begins with prefix, the empty one always");
}

void harness_cstr_ends_with(void)
{
    char x[MOST + 1u], y[MOST + 1u];
    usize n, m, same = 0u;
    const char *s = any_string(x, &n), *suffix = any_string(y, &m);
    while (same < m && same < n && s[n - 1u - same] == suffix[m - 1u - same])
        same++;
    __CPROVER_assert(cstr_ends_with(s, suffix) == (same == m), "s ends with suffix, the empty one always");
}

void control_false_claim(void)
{
    char x[MOST + 1u];
    usize n;
    const char* s = any_string(x, &n);
    __CPROVER_assert(cstr_len(s) != MOST, "FALSE: no string has MOST characters");
}
