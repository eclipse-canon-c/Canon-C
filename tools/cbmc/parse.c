/* parse.c -- util/parse.h's functions under CBMC, each against what the header
 * says, for every text of up to MOST characters (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. A text's characters are any but
 * zero, its length any up to MOST, in a buffer that ends with its terminator.
 * strtoll, strtoull, strtod and strtof are the harness's: they may read the text
 * to any place, one that is no number to its beginning, and give any value or say with
 * errno that it does not fit, as C99's may (7.20.1.3, 7.20.1.4). So what is
 * checked is what parse.h makes of them: which text it gives them, in which base,
 * with errno 0, and what it says of each of their answers. That they read a
 * number as C says is the C library's, and the tests'.
 *
 * control_false_claim states something false of parse_skip_ws, and must fail: a
 * run in which CBMC finds nothing wrong there means nothing.
 */
#include "util/parse.h"

#define MOST 4u     /* characters in a text, at most */

u64 nondet_u64(void);
u32 nondet_u32(void);
u8 nondet_u8(void);
f64 nondet_f64(void);
f32 nondet_f32(void);
bool nondet_bool(void);

static const char* g_text;      /* the text of the call */
static usize g_long;            /* its length */
static usize g_read;            /* how far the C library read it */
static int g_base, g_calls;
static bool g_range;            /* that the number does not fit */
static u64 g_number;
static f64 g_real;              /* strtod's, and strtof's, which it holds exactly */

static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

/* Any text: a buffer that its terminator ends. */
static const char* any_text(char* buf)
{
    usize n = any_place(MOST + 1u);
    for (u32 i = 0u; i < MOST; i++) {
        buf[i] = (char)nondet_u8();
        __CPROVER_assume(buf[i] != '\0');
    }
    buf[MOST] = '\0';
    g_text = buf + (MOST - n);
    g_long = n;
    return g_text;
}

/* What the four have in common. */
static void library(const char* s, char** end, int base)
{
    __CPROVER_assert(s == g_text && errno == 0, "the whole text, errno 0 before it");
    g_calls++;
    g_base = base;
    g_read = any_place(g_long + 1u);
    g_range = g_read > 0u && nondet_bool();
    if (g_range) errno = ERANGE;
    *end = (char*)(s + g_read);
}

long long strtoll(const char* s, char** end, int base)
{
    library(s, end, base);
    g_number = nondet_u64();
    return (long long)g_number;
}

unsigned long long strtoull(const char* s, char** end, int base)
{
    library(s, end, base);
    g_number = nondet_u64();
    return g_number;
}

double strtod(const char* s, char** end)
{
    library(s, end, 0);
    g_real = nondet_f64();
    return g_real;
}

/* In an f64: CPAchecker 4.3 stops on a static f32, which begins as 0, in every
 * harness of the file (VERIFY-445's run: "Expecting an integer value"). */
float strtof(const char* s, char** end)
{
    f32 number = nondet_f32();
    library(s, end, 0);
    g_real = number;
    return number;
}

static bool white(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

/* 16 for a text that begins as a hexadecimal number does, else 10. */
static int base_of(const char* s, usize n)
{
    usize i = (n > 0u && (s[0] == '+' || s[0] == '-')) ? 1u : 0u;
    return (n > i + 1u && s[i] == '0' && (s[i + 1u] == 'x' || s[i + 1u] == 'X')) ? 16 : 10;
}

void harness_parse_is_ws_(void)
{
    char c = (char)nondet_u8();
    __CPROVER_assert(parse_is_ws_(c) == white(c), "the six characters that the header lists");
}

void harness_parse_base_(void)
{
    char x[MOST + 1u];
    const char* s = any_text(x);
    __CPROVER_assert(parse_base_(s) == base_of(s, g_long), "16 after 0x or 0X, a sign before it or none, else 10");
}

void harness_parse_skip_ws(void)
{
    char x[MOST + 1u];
    const char *s = any_text(x), *r = parse_skip_ws(s);
    usize at = (usize)(r - s), i = any_place(MOST + 1u);
    __CPROVER_assert(at <= g_long && !white(*r), "the first that is not whitespace, or the end");
    __CPROVER_assert(i >= at || white(s[i]), "whitespace alone before it");
    __CPROVER_assert(parse_skip_ws(NULL) == NULL, "NULL for NULL");
}

void harness_parse_i64(void)
{
    char x[MOST + 1u];
    const char *s = any_text(x), *end = NULL;
    bool asks = nondet_bool(), bad = g_long == 0u || white(s[0]);
    result_i64_Error r = parse_i64(s, asks ? &end : NULL);
    __CPROVER_assert(g_calls == (bad ? 0 : 1) && (bad || g_base == base_of(s, g_long)), "read once, in decimal or in hexadecimal; no text, or whitespace first, not at all");
    if (bad || g_read == 0u)
        __CPROVER_assert(result_i64_Error_is_err(r) && result_i64_Error_unwrap_err(r) == ERR_PARSE_FAILED, "no number there");
    else if (g_range)
        __CPROVER_assert(result_i64_Error_is_err(r) && result_i64_Error_unwrap_err(r) == ERR_OVERFLOW, "one outside i64");
    else
        __CPROVER_assert(result_i64_Error_is_ok(r) && result_i64_Error_unwrap(r) == (i64)g_number, "the number read");
    __CPROVER_assert(end == (!asks ? NULL : result_i64_Error_is_ok(r) ? s + g_read : s), "where it ends, or the beginning on failure, if asked");
}

void harness_parse_u64(void)
{
    char x[MOST + 1u];
    const char *s = any_text(x), *end = NULL;
    bool asks = nondet_bool(), bad = g_long == 0u || white(s[0]) || s[0] == '-';
    result_u64_Error r = parse_u64(s, asks ? &end : NULL);
    __CPROVER_assert(g_calls == (bad ? 0 : 1) && (bad || g_base == base_of(s, g_long)), "read once, in decimal or in hexadecimal; no text, or whitespace or a minus first, not at all");
    if (bad || g_read == 0u)
        __CPROVER_assert(result_u64_Error_is_err(r) && result_u64_Error_unwrap_err(r) == ERR_PARSE_FAILED, "no number there");
    else if (g_range)
        __CPROVER_assert(result_u64_Error_is_err(r) && result_u64_Error_unwrap_err(r) == ERR_OVERFLOW, "one outside u64");
    else
        __CPROVER_assert(result_u64_Error_is_ok(r) && result_u64_Error_unwrap(r) == g_number, "the number read");
    __CPROVER_assert(end == (!asks ? NULL : result_u64_Error_is_ok(r) ? s + g_read : s), "where it ends, or the beginning on failure, if asked");
}

void harness_parse_f64(void)
{
    char x[MOST + 1u];
    const char *s = any_text(x), *end = NULL;
    bool asks = nondet_bool(), bad = g_long == 0u || white(s[0]);
    result_f64_Error r = parse_f64(s, asks ? &end : NULL);
    __CPROVER_assert(g_calls == (bad ? 0 : 1), "read once; no text, or whitespace first, not at all");
    if (bad || g_read == 0u) {
        __CPROVER_assert(result_f64_Error_is_err(r) && result_f64_Error_unwrap_err(r) == ERR_PARSE_FAILED, "no number there");
    } else {
        f64 v = result_f64_Error_unwrap(r);
        __CPROVER_assert(result_f64_Error_is_ok(r) && (v == g_real || (v != v && g_real != g_real)), "the number read, one that does not fit too");
        __CPROVER_assert(errno == (g_range ? ERANGE : 0), "and errno tells the one from the other");
    }
    __CPROVER_assert(end == (!asks ? NULL : result_f64_Error_is_ok(r) ? s + g_read : s), "where it ends, or the beginning on failure, if asked");
}

void harness_parse_f32(void)
{
    char x[MOST + 1u];
    const char *s = any_text(x), *end = NULL;
    bool asks = nondet_bool(), bad = g_long == 0u || white(s[0]);
    result_f32_Error r = parse_f32(s, asks ? &end : NULL);
    __CPROVER_assert(g_calls == (bad ? 0 : 1), "read once; no text, or whitespace first, not at all");
    if (bad || g_read == 0u) {
        __CPROVER_assert(result_f32_Error_is_err(r) && result_f32_Error_unwrap_err(r) == ERR_PARSE_FAILED, "no number there");
    } else {
        f32 v = result_f32_Error_unwrap(r);
        __CPROVER_assert(result_f32_Error_is_ok(r) && ((f64)v == g_real || (v != v && g_real != g_real)), "the number read, one that does not fit too");
        __CPROVER_assert(errno == (g_range ? ERANGE : 0), "and errno tells the one from the other");
    }
    __CPROVER_assert(end == (!asks ? NULL : result_f32_Error_is_ok(r) ? s + g_read : s), "where it ends, or the beginning on failure, if asked");
}

void control_false_claim(void)
{
    char x[MOST + 1u];
    const char* s = any_text(x);
    __CPROVER_assert(parse_skip_ws(s) == s, "FALSE: no text begins with whitespace");
}
