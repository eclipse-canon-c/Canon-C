/* hashmap_typed.c -- every function of data/hashmap/, at u64 -> int, under
 * CBMC, against what a map is for (tools/cbmc/cbmc.py, VERIFY-412): get finds
 * what insert stored, remove takes one key and no other, and a walk meets each
 * element once.
 *
 * WP's unit frama-c-hashmap proves the same of maps of any size since
 * VERIFY-414, from the order of the slots, which it states. This is a second
 * method, bit for bit, on small ones; and it has hashmap_range.h's and
 * hashmap_fmt.h's functions, which are not in that unit.
 *
 * Each harness starts from any sound map of 1, 2 or 4 slots, not from an empty
 * one: any keys, any values and any hash function, as many elements as the load
 * limit allows, in any order that Robin Hood's rule allows. It makes one call,
 * and asks for its answer, for what the other keys have, and that the map is
 * sound again. So what holds here holds after any number of calls. What a sound
 * map is, sound() says, by a look at every slot; what a map gives for a key,
 * held() says in the same way, not as hashmap_get finds it.
 *
 * One path, "default". No contract may fail, and the hash and equality functions
 * are given the map's context. The control: a false claim, which CBMC must
 * refute.
 */
#define CANON_CONTRACT_IMPL
#include "semantics/option/option.h"
#include "data/stringbuf.h"
#include "data/vec/vec.h"

#define SLOTS 4u                        /* slots of a map, at most: a power of 2 */
#define PIECES (2u + (5u * SLOTS))      /* pieces that a map's text is put together of, at most */

usize nondet_usize(void);
u64 nondet_u64(void);
u32 nondet_u32(void);
int nondet_int(void);
_Bool nondet_bool(void);

/* Any hash function: of its values CBMC knows no more than that equal keys have
 * the same. */
u64 __CPROVER_uninterpreted_hash(u64 key);

static int   g_object;      /* what a context points to */
static void* g_ctx;         /* the map's context: NULL, or that */

static u64 hash_u64(const u64* k, void* ctx)
{
    __CPROVER_assert(ctx == g_ctx, "the hash function is given the map's context");
    return __CPROVER_uninterpreted_hash(*k);
}

static bool eq_u64(const u64* a, const u64* b, void* ctx)
{
    __CPROVER_assert(ctx == g_ctx, "the equality is given the map's context");
    return *a == *b;
}

CANON_OPTION(u64)
CANON_OPTION(int)
DEFINE_VEC(static inline, u64)
DEFINE_VEC(static inline, int)

/* The pieces a text is made of, one after another, in place of a StringBuf's
 * characters: hashmap_fmt.h's calls, each of which may find no room. */
struct piece { int what; u64 number; };
enum { HEAD = 1, OPEN, KEY, ARROW, VALUE, LINE, SHUT };
static struct piece g_text[PIECES];
static usize        g_pieces;       /* asked for so far */
static usize        g_room;         /* there is room for so many */
static StringBuf    g_sb;

static bool piece(const StringBuf* sb, int what, u64 number)
{
    __CPROVER_assert(sb == &g_sb, "into the caller's StringBuf");
    __CPROVER_assert(g_pieces <= g_room, "nothing is written after the first piece that finds no room");
    __CPROVER_assert(g_pieces < PIECES, "nor more than the map's elements need");
    g_text[g_pieces].what   = what;
    g_text[g_pieces].number = number;
    g_pieces++;
    return g_pieces <= g_room;
}

static bool key_piece(StringBuf* sb, const u64* k) { return piece(sb, KEY, *k); }
static bool value_piece(StringBuf* sb, const int* v) { return piece(sb, VALUE, (u64)(i64)*v); }

/* The four texts that hashmap_fmt.h writes itself, told apart by their ends. */
static bool text_piece(StringBuf* sb, const char* s)
{
    int what = LINE;
    if (s[0] == ' ') {
        what = OPEN;
    } else if (s[0] == ']') {
        what = ARROW;
    } else if (s[0] == '}') {
        what = SHUT;
    }
    return piece(sb, what, 0u);
}

static f64 g_load;      /* the load factor in the first line */

static bool head_piece(StringBuf* sb, const char* fmt, unsigned long long len, unsigned long long cap, f64 load)
{
    (void)fmt;
    g_load = load;
    return piece(sb, HEAD, (len * 256u) + cap);
}

#define HASHMAP_KEY_TYPE   u64
#define HASHMAP_VAL_TYPE   int
#define HASHMAP_HASH_FN    hash_u64
#define HASHMAP_EQ_FN      eq_u64
#define HASHMAP_FMT_KEY_FN key_piece
#define HASHMAP_FMT_VAL_FN value_piece
#include "data/hashmap/hashmap.h"
#include "data/hashmap/hashmap_range.h"
#define stringbuf_append(sb, s) text_piece((sb), (s))
#define stringbuf_append_fmt(sb, fmt, len, cap, load) head_piece((sb), (fmt), (len), (cap), (load))
#include "data/hashmap/hashmap_fmt.h"
#undef stringbuf_append
#undef stringbuf_append_fmt

static hashmap_slot g_slots[SLOTS];
static hashmap      g_map;

/* ── A map, and what it holds ────────────────────────────────────────── */

/* Whether a slot holds this key, and its value. */
static bool held(u64 key, int* value)
{
    bool found = false;
    for (usize i = 0u; i < g_map.capacity; i++) {
        if (g_slots[i].occupied && (g_slots[i].key == key)) {
            found  = true;
            *value = g_slots[i].value;
        }
    }
    return found;
}

/* Each used slot has its key's hash, and lies as many places after the slot that
 * the hash names as it says. Where that is not 0, the slot before it is used too,
 * its element as far from home, less one at the most. No key is there twice. And
 * len counts the used slots, three quarters of them at the most. */
static bool sound(void)
{
    const usize cap  = g_map.capacity;
    usize       used = 0u;
    for (usize i = 0u; i < cap; i++) {
        const hashmap_slot s = g_slots[i];
        if (!s.occupied) { continue; }
        const u64          hash   = __CPROVER_uninterpreted_hash(s.key);
        const hashmap_slot before = g_slots[(i > 0u) ? (i - 1u) : (cap - 1u)];
        used++;
        if (s.hash != ((hash != 0u) ? hash : 1u)) { return false; }
        if ((s.psl >= cap) || ((((s.hash % cap) + s.psl) % cap) != i)) { return false; }
        if ((s.psl > 0u) && !(before.occupied && ((before.psl + 1u) >= s.psl))) { return false; }
        for (usize j = 0u; j < i; j++) {
            if (g_slots[j].occupied && (g_slots[j].key == s.key)) { return false; }
        }
    }
    return (g_map.len == used) && (used <= (cap - (cap / 4u))) && (g_map.slots == g_slots) && (g_map.ctx == g_ctx);
}

static void contract_fails(const char* file, int line, const char* func, const char* expr, const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(0, "no contract fails");
    __CPROVER_assume(0);
}

static void any_slots(void)
{
    for (usize i = 0u; i < SLOTS; i++) {
        g_slots[i].hash     = nondet_u64();
        g_slots[i].psl      = nondet_u32();
        g_slots[i].occupied = nondet_bool();
        g_slots[i].key      = nondet_u64();
        g_slots[i].value    = nondet_int();
    }
    g_ctx = nondet_bool() ? NULL : &g_object;
    contract_set_handler(contract_fails);
}

static void any_map(void)
{
    const u32 k = nondet_u32();
    __CPROVER_assume(k <= 2u);
    any_slots();
    g_map.slots    = g_slots;
    g_map.capacity = (usize)1u << k;
    g_map.len      = nondet_usize();
    g_map.ctx      = g_ctx;
    __CPROVER_assume(sound());
}

/* ── A map is made, and emptied ──────────────────────────────────────── */

void harness_hashmap_buffer_size(void)
{
    const usize             capacity = nondet_usize();
    const unsigned __int128 bytes    = (unsigned __int128)capacity * sizeof(hashmap_slot);
    __CPROVER_assert(hashmap_buffer_size(capacity) == ((bytes <= SIZE_MAX) ? (usize)bytes : 0u),
                     "the slots' bytes, or 0 where SIZE_MAX does not count them");
}

void harness_hashmap_init(void)
{
    const usize capacity = nondet_usize();
    const usize at       = nondet_usize();
    const usize bytes    = nondet_usize();
    const u64   key      = nondet_u64();
    int         v        = 0;
    any_slots();    /* what was in the buffer before does not matter */
    __CPROVER_assume((at <= sizeof(g_slots)) && (bytes <= (sizeof(g_slots) - at)));
    const bool    no_map  = nondet_bool();
    const bool    no_buf  = nondet_bool();
    const bytes_t buf     = bytes_from(no_buf ? NULL : ((u8*)g_slots + at), no_buf ? 0u : bytes);
    const bool    refused = no_map || no_buf || (capacity == 0u) || ((capacity & (capacity - 1u)) != 0u);
    const bool    fits    = (capacity <= SLOTS) && (bytes >= (capacity * sizeof(hashmap_slot)));
    const bool    aligned = (at % sizeof(u64)) == 0u;
    const result__Bool_Error r = hashmap_init(no_map ? NULL : &g_map, buf, capacity, g_ctx);
    __CPROVER_assert(r.is_ok == (!refused && fits && aligned),
                     "a power of two of slots, in a buffer that holds them and is aligned for them, and nothing else");
    if (r.is_ok) {
        __CPROVER_assert(r.val.ok, "Ok(true)");
        __CPROVER_assert((g_map.slots == (hashmap_slot*)buf.ptr) && (g_map.capacity == capacity), "over that buffer");
        __CPROVER_assert((g_map.len == 0u) && (g_map.ctx == g_ctx), "empty, with that context");
        for (usize i = 0u; i < capacity; i++) { __CPROVER_assert(!g_map.slots[i].occupied, "each slot free"); }
        if (at == 0u) { __CPROVER_assert(sound() && !held(key, &v), "a sound map, and no key in it"); }
    } else {
        __CPROVER_assert(r.val.err == ((!refused && !fits) ? ERR_BUFFER_TOO_SMALL : ERR_INVALID_ARG), "or its error");
    }
}

void harness_hashmap_clear(void)
{
    const u64 key = nondet_u64();
    int       v   = 0;
    any_map();
    const usize capacity = g_map.capacity;
    hashmap_clear(&g_map);
    __CPROVER_assert(sound() && (g_map.len == 0u) && (g_map.capacity == capacity), "sound, and as large as before");
    __CPROVER_assert(!held(key, &v), "no key is left");
}

/* ── What it counts ──────────────────────────────────────────────────── */

static usize used_slots(void)
{
    usize n = 0u;
    for (usize i = 0u; i < g_map.capacity; i++) { n += g_slots[i].occupied ? 1u : 0u; }
    return n;
}

void harness_hashmap_len(void)
{
    any_map();
    __CPROVER_assert(hashmap_len(&g_map) == used_slots(), "as many elements as used slots");
}

void harness_hashmap_capacity(void)
{
    any_map();
    __CPROVER_assert(hashmap_capacity(&g_map) == g_map.capacity, "its slots");
}

void harness_hashmap_is_empty(void)
{
    any_map();
    __CPROVER_assert(hashmap_is_empty(&g_map) == (used_slots() == 0u), "true exactly where no slot is used");
}

void harness_hashmap_load_factor(void)
{
    any_map();
    const f64 load = hashmap_load_factor(&g_map);
    __CPROVER_assert((load * (f64)g_map.capacity) == (f64)used_slots(), "the used slots' share of all");
    __CPROVER_assert((load >= 0.0) && (load <= 1.0), "from 0 to 1");
}

/* ── What it holds ───────────────────────────────────────────────────── */

void harness_hashmap_insert(void)
{
    const u64 key   = nondet_u64();
    const u64 other = nondet_u64();
    const int value = nondet_int();
    int       was   = 0;
    int       then  = 0;
    int       now   = 0;
    any_map();
    const usize len      = g_map.len;
    const bool  room     = len < (g_map.capacity - (g_map.capacity / 4u));
    const bool  had      = held(key, &was);
    const bool  had_that = held(other, &then);
    const result__Bool_Error r = hashmap_insert(&g_map, &key, &value);
    __CPROVER_assert(sound(), "the map is sound again");
    __CPROVER_assert(r.is_ok == (had || room), "refused only where a new key finds no room");
    __CPROVER_assert(r.is_ok || (r.val.err == ERR_CAPACITY_EXCEEDED), "and with that error");
    __CPROVER_assert(!r.is_ok || (r.val.ok == !had), "true for a new key, false for a new value");
    __CPROVER_assert(g_map.len == (len + ((r.is_ok && !had) ? 1u : 0u)), "one more for a new key alone");
    __CPROVER_assert(!r.is_ok || (held(key, &now) && (now == value)), "the key has the value");
    __CPROVER_assert((r.is_ok && (other == key)) || ((held(other, &now) == had_that) && (!had_that || (now == then))),
                     "every other key has what it had, and after a refusal each has");
}

void harness_hashmap_get(void)
{
    const u64 key = nondet_u64();
    int       v   = 0;
    any_map();
    const bool                 had = held(key, &v);
    const option_hashmap_val_t r   = hashmap_get(&g_map, &key);
    __CPROVER_assert(r.has_value == had, "found exactly where a slot holds the key");
    __CPROVER_assert(!had || (r.value == v), "its value");
}

void harness_hashmap_get_or_null(void)
{
    const u64 key   = nondet_u64();
    const int value = nondet_int();
    int       v     = 0;
    any_map();
    const bool had = held(key, &v);
    int* const p   = hashmap_get_or_null(&g_map, &key);
    __CPROVER_assert((p != NULL) == had, "found exactly where a slot holds the key");
    if (p != NULL) {
        __CPROVER_assert(*p == v, "its value");
        *p = value;
        __CPROVER_assert(sound() && held(key, &v) && (v == value), "a value written through it is the key's");
    }
}

void harness_hashmap_contains_key(void)
{
    const u64 key = nondet_u64();
    int       v   = 0;
    any_map();
    const bool                 had = held(key, &v);
    const option_hashmap_val_t r   = hashmap_get(&g_map, &key);
    const bool                 is  = hashmap_contains_key(&g_map, &key);
    __CPROVER_assert((r.has_value == had) && (is == r.has_value),
                     "true exactly where a slot holds the key, as hashmap_get says");
}

void harness_hashmap_remove(void)
{
    const u64 key   = nondet_u64();
    const u64 other = nondet_u64();
    int       was   = 0;
    int       then  = 0;
    int       now   = 0;
    any_map();
    const usize len      = g_map.len;
    const bool  had      = held(key, &was);
    const bool  had_that = held(other, &then);
    const result_hashmap_val_t_Error r = hashmap_remove(&g_map, &key);
    __CPROVER_assert(sound(), "the map is sound again");
    __CPROVER_assert(r.is_ok == had, "found exactly where a slot held the key");
    __CPROVER_assert(!had || (r.val.ok == was), "its value comes back");
    __CPROVER_assert(had || (r.val.err == ERR_NOT_FOUND), "and where none did, that error");
    __CPROVER_assert(g_map.len == (len - (had ? 1u : 0u)), "one fewer");
    __CPROVER_assert(!held(key, &now), "the key is gone");
    __CPROVER_assert((other == key) || ((held(other, &now) == had_that) && (!had_that || (now == then))),
                     "every other key has what it had");
}

/* ── Its elements, one after another ─────────────────────────────────── */

void harness_hashmap_iter_next(void)
{
    const usize from     = nondet_usize();
    usize       at       = from;
    const u64*  key      = NULL;
    const int*  v        = NULL;
    const bool  want_key = nondet_bool();
    const bool  want_v   = nondet_bool();
    any_map();
    const bool  met = hashmap_iter_next(&g_map, &at, want_key ? &key : NULL, want_v ? &v : NULL);
    const usize end = met ? (at - 1u) : g_map.capacity;
    for (usize i = from; i < end; i++) { __CPROVER_assert(!g_slots[i].occupied, "no used slot is passed over"); }
    if (met) {
        __CPROVER_assert((at > from) && (at <= g_map.capacity) && g_slots[at - 1u].occupied, "a used slot");
        __CPROVER_assert(!want_key || (key == &g_slots[at - 1u].key), "its key");
        __CPROVER_assert(!want_v || (v == &g_slots[at - 1u].value), "and its value");
    } else {
        __CPROVER_assert(at == ((from > g_map.capacity) ? from : g_map.capacity), "the end, and it stays there");
    }
}

/* What a collect leaves: what the vector had, then the elements in the slots'
 * order, as many as there is room for; and Ok exactly where all had room. */
#define COLLECTED(r, v, was, had, field)                                                          \
    do {                                                                                          \
        usize n_ = (had);                                                                         \
        for (usize i_ = 0u; i_ < g_map.capacity; i_++) {                                          \
            if (!g_slots[i_].occupied) { continue; }                                              \
            if (n_ < (v).capacity) {                                                              \
                __CPROVER_assert((v).items[n_] == g_slots[i_].field, "each element once, in order"); \
            }                                                                                     \
            n_++;                                                                                 \
        }                                                                                         \
        for (usize i_ = 0u; i_ < (had); i_++) {                                                   \
            __CPROVER_assert((v).items[i_] == (was)[i_], "after what was there");                 \
        }                                                                                         \
        __CPROVER_assert((r).is_ok == (n_ <= (v).capacity), "Ok exactly where all had room");     \
        __CPROVER_assert((v).len == ((n_ <= (v).capacity) ? n_ : (v).capacity), "no more, and no fewer"); \
        __CPROVER_assert((r).is_ok ? (r).val.ok : ((r).val.err == ERR_CAPACITY_EXCEEDED), "or that error"); \
        __CPROVER_assert(sound(), "and the map is as it was");                                    \
    } while (0)

void harness_hashmap_collect_keys(void)
{
    static u64  items[SLOTS + 1u];
    u64         was[SLOTS + 1u];
    const usize room = nondet_usize();
    const usize had  = nondet_usize();
    any_map();
    __CPROVER_assume((room >= 1u) && (room <= (SLOTS + 1u)) && (had <= room));
    for (usize i = 0u; i < (SLOTS + 1u); i++) { was[i] = items[i] = nondet_u64(); }
    vec_u64 v = vec_u64_init(items, room);
    v.len = had;
    const result__Bool_Error r = hashmap_collect_keys(&g_map, &v);
    COLLECTED(r, v, was, had, key);
    const result__Bool_Error none = nondet_bool() ? hashmap_collect_keys(NULL, &v) : hashmap_collect_keys(&g_map, NULL);
    __CPROVER_assert(!none.is_ok && (none.val.err == ERR_INVALID_ARG), "an error for NULL");
}

void harness_hashmap_collect_values(void)
{
    static int  items[SLOTS + 1u];
    int         was[SLOTS + 1u];
    const usize room = nondet_usize();
    const usize had  = nondet_usize();
    any_map();
    __CPROVER_assume((room >= 1u) && (room <= (SLOTS + 1u)) && (had <= room));
    for (usize i = 0u; i < (SLOTS + 1u); i++) { was[i] = items[i] = nondet_int(); }
    vec_int v = vec_int_init(items, room);
    v.len = had;
    const result__Bool_Error r = hashmap_collect_values(&g_map, &v);
    COLLECTED(r, v, was, had, value);
    const result__Bool_Error none = nondet_bool() ? hashmap_collect_values(NULL, &v)
                                                  : hashmap_collect_values(&g_map, NULL);
    __CPROVER_assert(!none.is_ok && (none.val.err == ERR_INVALID_ARG), "an error for NULL");
}

void harness_hashmap_to_stringbuf(void)
{
    any_map();
    g_pieces = 0u;
    g_room   = nondet_usize();
    const bool all = hashmap_to_stringbuf(&g_sb, &g_map);
    usize      n   = 0u;
#define NEXT(is, with) \
    do { \
        __CPROVER_assert((n >= g_pieces) || ((g_text[n].what == (is)) && (g_text[n].number == (with))), \
                         "the pieces of the text, in order"); \
        n++; \
    } while (0)
    NEXT(HEAD, (g_map.len * 256u) + g_map.capacity);
    __CPROVER_assert((g_load * (f64)g_map.capacity) == (f64)g_map.len, "the first line has the load factor");
    for (usize i = 0u; i < g_map.capacity; i++) {
        if (!g_slots[i].occupied) { continue; }
        NEXT(OPEN, 0u);
        NEXT(KEY, g_slots[i].key);
        NEXT(ARROW, 0u);
        NEXT(VALUE, (u64)(i64)g_slots[i].value);
        NEXT(LINE, 0u);
    }
    NEXT(SHUT, 0u);
    __CPROVER_assert(all == (n <= g_room), "true exactly where all of it had room");
    __CPROVER_assert(g_pieces == ((n <= g_room) ? n : (g_room + 1u)), "each piece once, up to the one that has none");
}

/* ── The control ─────────────────────────────────────────────────────── */

void control_false_claim(void)
{
    const u64 key = nondet_u64();
    any_map();
    __CPROVER_assert(!hashmap_contains_key(&g_map, &key), "false: no map holds any key");
}
