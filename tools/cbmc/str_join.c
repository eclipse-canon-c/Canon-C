/* str_join.c -- util/str/str_join.h's functions under CBMC, each against what
 * the header says, for up to MOST parts of up to LONG characters and a separator
 * of up to LONG (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. The parts' and the separator's
 * characters are any, their lengths any up to LONG; a part or the separator may
 * be NULL where the header takes that. The whole text is made here, a character
 * at a time, and the function's is held to it: every character, its terminator,
 * and that nothing past it is written; or the empty string, where it does not
 * fit. An allocation succeeds or not.
 *
 * control_false_claim states something false of str_join, and must fail: a run
 * in which CBMC finds nothing wrong there means nothing.
 */
#include "util/str/str_join.h"

#define MOST 2u     /* parts, at most */
#define LONG 2u     /* characters in one, at most */
#define ROOM 8u     /* bytes in a destination: the longest text and two more */

u32 nondet_u32(void);
u8 nondet_u8(void);
bool nondet_bool(void);

static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

/* Any view, a zero byte among its own. */
static str_t any_view(char* buf)
{
    usize n = any_place(LONG + 1u);
    for (u32 i = 0u; i < LONG; i++)
        buf[i] = (char)nondet_u8();
    return str_from((n == 0u && nondet_bool()) ? NULL : buf, n);
}

/* Any string, in a buffer that its terminator ends. */
static const char* any_string(char* buf)
{
    usize n = any_place(LONG + 1u);
    for (u32 i = 0u; i < LONG; i++) {
        buf[i] = (char)nondet_u8();
        __CPROVER_assume(buf[i] != '\0');
    }
    buf[LONG] = '\0';
    return buf + (LONG - n);
}

/* The whole text, a character at a time. */
typedef struct { usize n; char c[MOST * LONG + LONG + 1u]; } whole;

static void add(whole* w, const char* p, usize n)
{
    for (usize i = 0u; i < n; i++)
        w->c[w->n++] = p[i];
}

static usize long_as(const char* s)
{
    usize n = 0u;
    while (s[n] != '\0') n++;
    return n;
}

/* What a join leaves in dest. */
static void as_joined(const char* dest, const char* was, usize size, bool ok, bool can, const whole* w)
{
    usize i = any_place(ROOM);
    __CPROVER_assert(ok == (can && w->n < size), "joined where the whole and a terminator fit");
    if (!ok)
        __CPROVER_assert(dest[0] == '\0' && (i < size || dest[i] == was[i]), "else the empty string, in the buffer");
    else
        __CPROVER_assert(dest[i] == (i < w->n ? w->c[i] : i == w->n ? '\0' : was[i]), "the parts, a separator between, and nothing past them");
}

void harness_str_join(void)
{
    char p[MOST][LONG], x[LONG], dest[ROOM], was[ROOM];
    str_t parts[MOST], sep = any_view(x);
    usize count = any_place(MOST + 1u), size = any_place(ROOM) + 1u;
    whole w = {0u, {0}};
    for (u32 i = 0u; i < ROOM; i++)
        was[i] = dest[i] = (char)nondet_u8();
    for (usize k = 0u; k < MOST; k++)
        parts[k] = any_view(p[k]);
    for (usize k = 0u; k < count; k++) {
        if (k > 0u) add(&w, x, sep.len);
        add(&w, p[k], parts[k].len);
    }
    bool ok = str_join(dest, size, (count == 0u && nondet_bool()) ? NULL : parts, count, sep);
    as_joined(dest, was, size, ok, true, &w);
}

/* Any strings to join, NULL among them, and the whole of them; false if one that counts is NULL. */
static bool any_strings(char p[MOST][LONG + 1u], const char** parts, usize count, const char* sep, whole* w)
{
    bool can = true;
    for (usize k = 0u; k < MOST; k++)
        parts[k] = nondet_bool() ? NULL : any_string(p[k]);
    for (usize k = 0u; k < count; k++) {
        if (parts[k] == NULL) {
            can = false;
        } else if (can) {
            if (k > 0u && sep != NULL) add(w, sep, long_as(sep));
            add(w, parts[k], long_as(parts[k]));
        }
    }
    return can;
}

void harness_cstr_join(void)
{
    char p[MOST][LONG + 1u], x[LONG + 1u], dest[ROOM], was[ROOM];
    const char *parts[MOST], *sep = nondet_bool() ? NULL : any_string(x);
    usize count = any_place(MOST + 1u), size = any_place(ROOM) + 1u;
    whole w = {0u, {0}};
    for (u32 i = 0u; i < ROOM; i++)
        was[i] = dest[i] = (char)nondet_u8();
    bool can = any_strings(p, parts, count, sep, &w);
    bool ok = cstr_join(dest, size, (count == 0u && nondet_bool()) ? NULL : parts, count, sep);
    as_joined(dest, was, size, ok, can, &w);
}

void harness_cstr_alloc_join(void)
{
    char p[MOST][LONG + 1u], x[LONG + 1u];
    const char *parts[MOST], *sep = nondet_bool() ? NULL : any_string(x);
    usize count = any_place(MOST + 1u);
    whole w = {0u, {0}};
    bool can = any_strings(p, parts, count, sep, &w);
    option_charp r = cstr_alloc_join((count == 0u && nondet_bool()) ? NULL : parts, count, sep);
    if (!can)
        __CPROVER_assert(option_charp_is_none(r), "None where a part is NULL");
    if (option_charp_is_some(r)) {
        char* all = option_charp_unwrap(r);
        usize i = any_place(w.n + 1u);
        __CPROVER_assert(all[i] == (i < w.n ? w.c[i] : '\0'), "the parts, a separator between, in a string of its own");
        cstr_free(all);
    }
}

void control_false_claim(void)
{
    char p[LONG], dest[ROOM];
    str_t part = any_view(p);
    str_join(dest, ROOM, &part, 1u, str_empty());
    __CPROVER_assert(dest[0] == '\0', "FALSE: every text joined is empty");
}
