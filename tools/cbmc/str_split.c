/* str_split.c -- util/str/str_split.h's functions under CBMC, each against what
 * the header says, for every text of up to MOST characters (tools/cbmc/cbmc.py,
 * VERIFY-389).
 *
 * One harness a function, harness_<function>. A text's characters are any, its
 * length any up to MOST. A split is held to a list of the parts made here, one
 * character at a time: how many there are, and where one of them, any, begins
 * and ends; with room for all of them or for fewer, down to none. The trims work
 * on a string in a buffer that its terminator ends.
 *
 * control_false_claim states something false of str_split, and must fail: a run
 * in which CBMC finds nothing wrong there means nothing.
 */
#include "util/str/str_split.h"

#define MOST 4u             /* characters in a text, at most */
#define PARTS (MOST + 1u)   /* and so the parts it can have */

u32 nondet_u32(void);
u8 nondet_u8(void);
bool nondet_bool(void);

static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

/* A part to tell from others: its length any. */
static str_t any_part(void)
{
    str_t v;
    v.ptr = NULL;
    v.len = nondet_u32();
    return v;
}

/* Any text over buf. */
static str_t any_text(char* buf)
{
    u32 n = nondet_u32();
    __CPROVER_assume(n <= MOST);
    for (u32 i = 0u; i < MOST; i++)
        buf[i] = (char)nondet_u8();
    return str_from((n == 0u && nondet_bool()) ? NULL : buf, n);
}

/* The parts of a text: where each begins, and its length. */
typedef struct { usize n; usize at[PARTS]; usize len[PARTS]; } cut;

static cut cut_at(const char* x, usize n, char delim, bool keep)
{
    cut c = {0u, {0u}, {0u}};
    usize from = 0u;
    if (n == 0u) return c;
    for (usize i = 0u; i <= n; i++)
        if (i == n || x[i] == delim) {
            if (keep || i > from) {
                c.at[c.n] = from;
                c.len[c.n] = i - from;
                c.n++;
            }
            from = i + 1u;
        }
    return c;
}

/* What both splits promise of the parts and the answer. */
static void as_cut(const char* x, cut c, result_usize_Error r, const str_t* parts, const str_t* was, usize room)
{
    usize k = any_place(PARTS);
    if (c.n <= room)
        __CPROVER_assert(result_usize_Error_is_ok(r) && result_usize_Error_unwrap(r) == c.n, "how many parts there are");
    else
        __CPROVER_assert(result_usize_Error_is_err(r) && result_usize_Error_unwrap_err(r) == ERR_CAPACITY_EXCEEDED, "or that they do not fit");
    if (k < c.n && k < room)
        __CPROVER_assert(parts[k].ptr == x + c.at[k] && parts[k].len == c.len[k], "each part in its place, those that fit where some do not");
    else
        __CPROVER_assert(parts[k].ptr == was[k].ptr && parts[k].len == was[k].len, "and nothing else written");
}

void harness_split_add_(void)
{
    str_t parts[2] = {{NULL, 7u}, {NULL, 8u}}, part = any_part();
    usize count = any_place(4u), was = count, room = any_place(3u);
    bool ok = split_add_(parts, room, &count, part);
    __CPROVER_assert(ok == (was < room) && count == was + (ok ? 1u : 0u), "added where there is room, and counted");
    for (usize i = 0u; i < 2u; i++)
        __CPROVER_assert(parts[i].len == (ok && i == was ? part.len : 7u + i), "in its place, and nothing else written");
}

void harness_str_split(void)
{
    char x[MOST], delim = (char)nondet_u8();
    str_t s = any_text(x), parts[PARTS], was[PARTS];
    usize room = any_place(PARTS + 1u);
    for (usize i = 0u; i < PARTS; i++)
        parts[i] = was[i] = any_part();
    result_usize_Error r = str_split(s, delim, (room == 0u && nondet_bool()) ? NULL : parts, room);
    as_cut(x, cut_at(x, s.len, delim, false), r, parts, was, room);
}

void harness_str_split_keep_empty(void)
{
    char x[MOST], delim = (char)nondet_u8();
    str_t s = any_text(x), parts[PARTS], was[PARTS];
    usize room = any_place(PARTS + 1u);
    for (usize i = 0u; i < PARTS; i++)
        parts[i] = was[i] = any_part();
    result_usize_Error r = str_split_keep_empty(s, delim, (room == 0u && nondet_bool()) ? NULL : parts, room);
    as_cut(x, cut_at(x, s.len, delim, true), r, parts, was, room);
}

/* Any string of up to MOST characters, in a buffer that its terminator ends, and a copy. */
static char* any_string(char* buf, char* was, usize* n)
{
    u32 k = nondet_u32();
    __CPROVER_assume(k <= MOST);
    for (u32 i = 0u; i < MOST; i++) {
        buf[i] = (char)nondet_u8();
        __CPROVER_assume(buf[i] != '\0');
    }
    buf[MOST] = '\0';
    for (u32 i = 0u; i <= MOST; i++)
        was[i] = i <= k ? buf[MOST - k + i] : '\0';
    *n = k;
    return buf + (MOST - k);
}

/* s holds what is left of was, n characters, without those at its ends that go. */
static void as_trimmed(const char* s, const char* was, usize n, const bool* goes)
{
    usize from = 0u, to = n, i = any_place(MOST + 1u);
    while (from < n && goes[from]) from++;
    while (to > from && goes[to - 1u]) to--;
    if (i <= to - from)
        __CPROVER_assert(s[i] == (i < to - from ? was[from + i] : '\0'), "what is left, moved to the front, and its terminator");
}

void harness_cstr_trim_char_inplace(void)
{
    char x[MOST + 1u], was[MOST + 1u], c = (char)nondet_u8();
    bool goes[MOST];
    usize n;
    char* s = any_string(x, was, &n);
    __CPROVER_assume(c != '\0');        /* no string holds one */
    for (usize i = 0u; i < MOST; i++)
        goes[i] = was[i] == c;
    __CPROVER_assert(cstr_trim_char_inplace(s, c) == s, "the same string");
    as_trimmed(s, was, n, goes);
}

void harness_cstr_trim_whitespace_inplace(void)
{
    char x[MOST + 1u], was[MOST + 1u];
    bool goes[MOST];
    usize n;
    char* s = any_string(x, was, &n);
    for (usize i = 0u; i < MOST; i++)
        goes[i] = was[i] == ' ' || (was[i] >= '\t' && was[i] <= '\r');
    __CPROVER_assert(cstr_trim_whitespace_inplace(s) == s, "the same string");
    as_trimmed(s, was, n, goes);
}

void control_false_claim(void)
{
    char x[MOST];
    str_t s = any_text(x), parts[PARTS];
    result_usize_Error r = str_split(s, ',', parts, PARTS);
    __CPROVER_assert(result_usize_Error_unwrap(r) != 2u, "FALSE: no text has two parts");
}
