/* intern.c -- util/str/intern.h's functions under CBMC, each against what the
 * header says (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. A text has up to LONG bytes, any, a
 * zero among them; a pool has up to SLOTS places, and its arena any room, so that
 * the pool fills and the arena runs out. Three texts go into a pool one after
 * another, each any, two of them alike or not: each answer is held to what the
 * header promises of it and of those before.
 *
 * control_false_claim states something false of intern_string, and must fail: a
 * run in which CBMC finds nothing wrong there means nothing.
 */
#include "util/str/intern.h"

#define LONG 2u     /* bytes in a text, at most */
#define SLOTS 2u    /* places in a pool, at most */
#define ROOM 64u    /* bytes in an arena: a table of two places, the empty text, and one more */

u64 nondet_u64(void);
u32 nondet_u32(void);
u8 nondet_u8(void);
bool nondet_bool(void);

/* Bytes, not words: CBMC 5.95.1 loses what memcpy() writes into words where the size is any. */
static char g_memory[ROOM];

static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

static str_t any_text(char* buf)
{
    usize n = any_place(LONG + 1u);
    for (u32 i = 0u; i < LONG; i++)
        buf[i] = (char)nondet_u8();
    return str_from((n == 0u && nondet_bool()) ? NULL : buf, n);
}

static bool alike(str_t a, str_t b)
{
    if (a.len != b.len) return false;
    for (usize i = 0u; i < a.len; i++)
        if (a.ptr[i] != b.ptr[i]) return false;
    return true;
}

/* An arena with any room left up to ROOM, in steps of a table's place. */
static void any_arena(Arena* a)
{
    arena_init(a, g_memory, ROOM);
    usize gone = 8u * any_place(ROOM / 8u);
    if (gone > 0u) (void)arena_alloc(a, gone);
}

void harness_intern_hash_(void)
{
    char x[LONG];
    str_t s = any_text(x);
    u64 h = 0xCBF29CE484222325ULL;      /* FNV-1a's offset basis */
    for (usize i = 0u; i < s.len; i++) {
        h ^= (unsigned char)x[i];       /* times 2^40 + 0x1B3, its prime, by shifts */
        h += (h << 1u) + (h << 4u) + (h << 5u) + (h << 7u) + (h << 8u) + (h << 40u);
    }
    __CPROVER_assert(intern_hash_(s.ptr, s.len) == (h != 0u ? h : 1u), "FNV-1a's 64 bits, 1 where they are 0");
}

void harness_intern_pool_init(void)
{
    Arena a;
    InternPool p;
    usize places = nondet_bool() ? any_place(SLOTS) + 1u : (usize)nondet_u64();
    __CPROVER_assume(places > 0u && (places <= SLOTS || places > ROOM));
    any_arena(&a);
    usize used = arena_used(&a), left = arena_remaining(&a);
    usize pad = ptr_align_padding((u8*)g_memory + used, CANON_DEFAULT_ALIGN);
    bool ok = intern_pool_init(&p, &a, places);
    __CPROVER_assert(ok == (places <= SLOTS && pad + places * sizeof(str_t) + 1u <= left), "made where the table and the empty text fit");
    if (ok) {
        usize i = any_place(places), full = 0u;
        for (usize k = 0u; k < places; k++)
            full += p.entries[k].ptr != NULL;
        __CPROVER_assert(p.capacity == places && intern_count(&p) == 1u && full == 1u, "one text in it");
        __CPROVER_assert(p.entries[i].len == 0u && (p.entries[i].ptr == NULL || p.entries[i].ptr[0] == '\0'), "the empty one, every other place free");
        str_t s = result_str_t_Error_unwrap(intern_string(&p, str_empty()));
        __CPROVER_assert(s.ptr != NULL && s.len == 0u && intern_count(&p) == 1u, "which is then there");
    } else {
        __CPROVER_assert(arena_used(&a) == used && p.entries == NULL, "else the arena is as it was, and the pool not to be used");
    }
}

/* The slot of a text in a table that intern_string() made: the one that holds it, or
 * the empty one where it goes, or none in a full table without it. */
void harness_intern_slot_(void)
{
    char x[2][LONG];
    Arena a;
    InternPool p;
    usize places = nondet_bool() ? 1u : SLOTS, there = 0u, empty = 0u;
    any_arena(&a);
    if (!intern_pool_init(&p, &a, places)) return;
    (void)intern_string(&p, any_text(x[0]));
    str_t s = any_text(x[1]);
    for (usize i = 0u; i < places; i++) {
        there += p.entries[i].ptr != NULL && alike(p.entries[i], s);
        empty += p.entries[i].ptr == NULL;
    }
    usize i = intern_slot_(&p, s);
    if (there > 0u)
        __CPROVER_assert(i < places && p.entries[i].ptr != NULL && alike(p.entries[i], s), "the slot that holds the text");
    else if (empty > 0u)
        __CPROVER_assert(i < places && p.entries[i].ptr == NULL, "an empty slot for one that is new");
    else
        __CPROVER_assert(i == places, "the capacity where the table is full");
}

void harness_intern_copy_(void)
{
    char x[LONG];
    Arena a;
    any_arena(&a);
    str_t s = any_text(x);
    usize used = arena_used(&a), left = arena_remaining(&a);
    usize pad = ptr_align_padding((u8*)g_memory + used, CANON_DEFAULT_ALIGN);
    char* copy = intern_copy_(&a, s);
    __CPROVER_assert((copy != NULL) == (pad + s.len + 1u <= left), "a copy where there is room for it");
    if (copy != NULL) {
        __CPROVER_assert(copy == g_memory + used + pad && arena_used(&a) == used + pad + s.len + 1u, "in what the arena had left");
        __CPROVER_assert(alike(str_from(copy, s.len), s) && copy[s.len] == '\0', "the text's bytes, a terminator after them");
    } else {
        __CPROVER_assert(arena_used(&a) == used, "else the arena is as it was");
    }
}

/* What the pool answers for s, held to the texts it had: those of had[0..n). */
static bool intern(InternPool* p, Arena* a, str_t s, str_t* had, usize* n)
{
    usize was = intern_count(p), used = arena_used(a), at = *n;
    for (usize i = 0u; i < *n; i++)
        if (alike(had[i], s)) at = i;
    result_str_t_Error r = intern_string(p, s);
    if (at < *n) {
        __CPROVER_assert(result_str_t_Error_is_ok(r), "a text that is there is found");
        str_t v = result_str_t_Error_unwrap(r);
        __CPROVER_assert(intern_equals(v, had[at]) && v.len == s.len, "the same view each time");
        __CPROVER_assert(intern_count(p) == was && arena_used(a) == used, "nothing is added");
        return true;
    }
    if (result_str_t_Error_is_err(r)) {
        Error e = result_str_t_Error_unwrap_err(r);
        __CPROVER_assert(e == (was == p->capacity ? ERR_CAPACITY_EXCEEDED : ERR_OUT_OF_MEMORY), "no place for it, or no room in the arena");
        __CPROVER_assert(e == ERR_CAPACITY_EXCEEDED || ptr_align_padding((u8*)g_memory + used, CANON_DEFAULT_ALIGN) + s.len + 1u > arena_remaining(a), "no room only where there is none");
        __CPROVER_assert(intern_count(p) == was && arena_used(a) == used, "and nothing is added");
        return false;
    }
    str_t v = result_str_t_Error_unwrap(r);
    __CPROVER_assert(v.ptr != NULL && v.ptr != s.ptr && alike(v, s) && v.ptr[v.len] == '\0', "a copy of its own, a terminator after it");
    for (usize i = 0u; i < *n; i++)
        __CPROVER_assert(!intern_equals(v, had[i]), "another view than each other text's");
    __CPROVER_assert(intern_count(p) == was + 1u, "one more");
    had[(*n)++] = v;
    return true;
}

void harness_intern_string(void)
{
    char x[2][LONG];
    Arena a;
    InternPool p;
    str_t had[4];
    usize n = 0u, places = nondet_bool() ? 1u : SLOTS;
    any_arena(&a);
    if (!intern_pool_init(&p, &a, places)) return;
    had[n++] = result_str_t_Error_unwrap(intern_string(&p, str_empty()));   /* there from the start */
    for (usize k = 0u; k < 2u; k++)
        (void)intern(&p, &a, any_text(x[k]), had, &n);
}

void harness_intern_equals(void)
{
    char x[LONG];
    usize i = any_place(LONG), j = any_place(LONG);
    __CPROVER_assert(intern_equals(str_from(x + i, 1u), str_from(x + j, 1u)) == (i == j), "the same place");
}

void harness_intern_count(void)
{
    InternPool p = {NULL, NULL, 0u, nondet_u64()};
    __CPROVER_assert(intern_count(&p) == p.count, "the texts in the pool");
}

void harness_intern_load_factor(void)
{
    InternPool p = {NULL, NULL, nondet_u8(), nondet_u8()};
    __CPROVER_assume(p.count <= p.capacity);
    f64 f = intern_load_factor(&p);
    __CPROVER_assert(f >= 0.0 && f <= 1.0, "from 0 to 1");
    __CPROVER_assert((f == 0.0) == (p.count == 0u) && (f == 1.0) == (p.count == p.capacity && p.capacity > 0u), "0 for none, 1 for a full pool alone");
}

void control_false_claim(void)
{
    char x[LONG];
    Arena a;
    InternPool p;
    arena_init(&a, g_memory, ROOM);
    if (!intern_pool_init(&p, &a, SLOTS)) return;
    (void)intern_string(&p, any_text(x));
    __CPROVER_assert(intern_count(&p) == 1u, "FALSE: no text is ever added");
}
