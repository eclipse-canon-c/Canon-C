/* str_view.c -- util/str/str_view.h's functions under CBMC, each against what
 * the header says, for every view of up to MOST bytes (tools/cbmc/cbmc.py,
 * VERIFY-389).
 *
 * One harness a function, harness_<function>. A view's bytes are any, a zero
 * among them, its length any up to MOST, and its pointer NULL or not where the
 * length is 0. A place in it is itself nondeterministic: CBMC proves the claim
 * at each one. No function writes to a view.
 *
 * control_false_claim states something false of str_compare, and must fail: a
 * run in which CBMC finds nothing wrong there means nothing.
 */
#include "util/str/str_view.h"

#define MOST 3u     /* bytes in a view, at most */

u32 nondet_u32(void);
u8 nondet_u8(void);
bool nondet_bool(void);

/* Any view over buf. */
static str_t any_view(char* buf)
{
    u32 n = nondet_u32();
    __CPROVER_assume(n <= MOST);
    for (u32 i = 0u; i < MOST; i++)
        buf[i] = (char)nondet_u8();
    return str_from((n == 0u && nondet_bool()) ? NULL : buf, n);
}

/* A place in a view: any below n. */
static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

/* What the header lists: space, tab, newline, carriage return, form feed, vertical tab. */
static bool white(char c)
{
    const int x = (unsigned char)c;
    return x == 0x20 || x == 0x09 || x == 0x0A || x == 0x0D || x == 0x0C || x == 0x0B;
}

void harness_str_compare(void)
{
    char x[MOST], y[MOST];
    str_t a = any_view(x), b = any_view(y);
    int r = str_compare(a, b);
    usize same = 0u;    /* how many bytes they begin with alike */
    while (same < a.len && same < b.len && x[same] == y[same])
        same++;
    if (same < a.len && same < b.len)
        __CPROVER_assert((r < 0) == ((unsigned char)x[same] < (unsigned char)y[same]) && r != 0, "the first byte that differs decides");
    else
        __CPROVER_assert((r < 0) == (a.len < b.len) && (r > 0) == (a.len > b.len), "else the shorter comes first, and equal ones give 0");
}

void harness_str_find_char(void)
{
    char x[MOST];
    str_t s = any_view(x);
    char c = (char)nondet_u8();
    option_usize r = str_find_char(s, c);
    if (option_usize_is_some(r)) {
        usize at = option_usize_unwrap(r);
        __CPROVER_assert(at < s.len && x[at] == c, "the index of a c");
        if (at > 0u) {
            usize i = any_place(at);
            __CPROVER_assert(x[i] != c, "and of the first");
        }
    } else if (s.len > 0u) {
        usize i = any_place(s.len);
        __CPROVER_assert(x[i] != c, "None: there is none");
    }
}

void harness_str_is_ws_(void)
{
    char c = (char)nondet_u8();
    __CPROVER_assert(str_is_ws_(c) == white(c), "the six characters that the header lists");
}

void harness_str_trim_whitespace(void)
{
    char x[MOST];
    str_t s = any_view(x), r = str_trim_whitespace(s);
    usize kept = 0u;
    for (usize i = 0u; i < s.len; i++)
        kept += !white(x[i]);
    if (kept == 0u) {
        __CPROVER_assert(r.len == 0u, "whitespace alone, or nothing: an empty view");
    } else {
        usize from = (usize)(r.ptr - x), i = any_place(s.len);
        __CPROVER_assert(from <= s.len && r.len >= 1u && r.len <= s.len - from, "a part of s");
        __CPROVER_assert(!white(x[from]) && !white(x[from + r.len - 1u]), "that neither begins nor ends in whitespace");
        __CPROVER_assert((i >= from && i < from + r.len) || white(x[i]), "and what is left out is whitespace");
    }
}

void harness_str_to_cstr(void)
{
    char x[MOST], dest[MOST + 2u], was[MOST + 2u];
    str_t s = any_view(x);
    u32 size = nondet_u32();
    __CPROVER_assume(size <= MOST + 2u);
    for (u32 i = 0u; i < MOST + 2u; i++)
        was[i] = dest[i] = (char)nondet_u8();
    bool ok = str_to_cstr(dest, size, s);
    usize i = any_place(MOST + 2u);
    __CPROVER_assert(ok == (size > s.len), "copied where s.len + 1 bytes fit");
    __CPROVER_assert(dest[i] == (!ok || i > s.len ? was[i] : i == s.len ? '\0' : x[i]), "the view, its terminator, and nothing else written");
}

void control_false_claim(void)
{
    char x[MOST], y[MOST];
    str_t a = any_view(x), b = any_view(y);
    __CPROVER_assert(str_compare(a, b) <= 0, "FALSE: no view is greater than another");
}
