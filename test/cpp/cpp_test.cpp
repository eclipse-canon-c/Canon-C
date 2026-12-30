/***************************************************************************
 * Copyright (C) 2026 Eclipse Canon-C contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * AI Disclosure: This file was largely AI-generated.
 * The AI-generated portions may be considered public domain (CC0-1.0)
 * and not subject to the project's licence. The human contributor has
 * reviewed and verified that the code is correct.
 *
 * SPDX-License-Identifier: MIT AND CC0-1.0
 **************************************************************************/

/**
 * @file cpp_test.cpp
 * @brief Canon-C's headers in a C++17 program (VERIFY-335)
 *
 * Every public header, with the C++ standard library after them, or before
 * them where CANON_CPP_STD_FIRST is defined; 21 · C++ builds both, at C++17
 * and later, with GCC, Clang, Apple's Clang and Visual C++, each at the
 * warnings the C tests have, -Wpedantic among them. CANON_CPP_NO_STD leaves
 * the standard library out, for a target that has none.
 *
 * Covers what a C++ program does that a C one does not:
 *   - the types it brings: scoped enums, classes with constructors, bool
 *   - lambdas where the library takes a function
 *   - views of std::string and std::vector
 *   - a contract handler that throws
 *   - another C++ file, which defines containers of a class for this one
 *   - a C file in the same program, whose values cross both ways
 *
 * The library's own behaviour is the 63 tests' to check, which 21 · C++
 * builds as C++ too.
 */

#if !defined(CANON_CPP_NO_STD) && defined(CANON_CPP_STD_FIRST)
#include "test/cpp/cpp_std.h"
#endif

#define CANON_CONTRACT_IMPL

#include "test/cpp/cpp_headers.h"
#include "test/cpp/cpp_test_c.h"
#include "test/cpp/cpp_test_types.h"

#if !defined(CANON_CPP_NO_STD) && !defined(CANON_CPP_STD_FIRST)
#include "test/cpp/cpp_std.h"
#endif

#include <stdio.h>
#include <string.h>

/* ── The least of a test program ─────────────────────────────────────────── */

static int g_failed = 0;

#define EXPECT(cond)                                                  \
    do {                                                              \
        if (!(cond)) {                                                \
            fprintf(stderr, "FAIL %s:%d  %s\n",                      \
                    __FILE__, __LINE__, #cond);                       \
            g_failed++;                                               \
        }                                                             \
    } while (0)

/* ── What is decided at compile time ─────────────────────────────────────── */

static_require(sizeof(_Bool) == sizeof(bool), bool_and_Bool_are_one_type);
static_require(ALIGN_OF(f64) == alignof(double), align_of_is_alignof);
static_require(ALIGN_OF(Point) == alignof(int), align_of_a_struct);

#ifdef CANON_UNREACHABLE_IS_CANON
#error "unreachable() is a macro, which std::unreachable() does not survive"
#endif

#ifndef CANON_CPP_NO_STD
static_assert(std::is_same<_Bool, bool>::value, "_Bool is bool");
static_assert(std::is_trivially_copyable<option_Id>::value, "an option is copied byte for byte");
static_assert(std::is_trivial<option_Point>::value && std::is_standard_layout<option_Point>::value, "an option of a C type is a C type");
static_assert(std::is_trivial<result_Point_Error>::value && std::is_standard_layout<result_Point_Error>::value, "so is a result");
static_assert(std::is_trivial<vec_int>::value && std::is_trivial<Arena>::value && std::is_trivial<str_t>::value, "and a container, an arena, a view");
#endif

/* ── Options and results ─────────────────────────────────────────────────── */

int Counted::alive = 0;

static void test_options(void)
{
    /* None's value is zero, an enum's too, which C++ does not make from {0} */
    EXPECT(option_Color_is_none(option_Color_none()));
    EXPECT(option_Level_unwrap_or(option_Level_none(), Level::high) == Level::high);
    EXPECT(option_Level_unwrap(option_Level_some(Level::low)) == Level::low);
    EXPECT(option_Id_unwrap(option_Id_some(Id(7))).value() == 7);
    EXPECT(option_Id_none().value.value() == 0);
    EXPECT(strcmp(option_cstring_unwrap(option_cstring_some("text")), "text") == 0);

    /* a type with copies of its own, which C++ makes and ends */
    {
        const option_Counted some = option_Counted_some(Counted(3));
        option_Counted copy = some;
        EXPECT(Counted::alive == 2 && option_Counted_unwrap(copy).value() == 3);
        copy = option_Counted_none();
        EXPECT(option_Counted_unwrap_or(copy, Counted(4)).value() == 4 && option_Counted_is_some(some));
    }
    EXPECT(Counted::alive == 0);

    /* lambdas, without a capture, are functions */
    option_int doubled = option_int_map(option_int_some(21), [](int v) { return 2 * v; });
    EXPECT(option_int_unwrap(doubled) == 42);
    option_int odd = option_int_filter(doubled, [](int v) { return v % 2 != 0; });
    EXPECT(option_int_is_none(odd));
    option_int chained = option_int_and_then(doubled, [](int v) { return v > 40 ? option_int_some(v - 40) : option_int_none(); });
    EXPECT(option_int_unwrap(chained) == 2);
    EXPECT(option_int_is_none(option_int_take(&doubled)) == false && option_int_is_none(doubled));

    /* the members are public in both languages */
    auto [has_value, value] = option_int_some(5);
    EXPECT(has_value && value == 5);
}

static void test_results(void)
{
    result_Level_Error ok = result_Level_Error_ok(Level::high);
    result_Level_Error bad = result_Level_Error_err(ERR_TIMEOUT);
    EXPECT(result_Level_Error_is_ok(ok) && result_Level_Error_unwrap(ok) == Level::high);
    EXPECT(result_Level_Error_is_err(bad) && result_Level_Error_unwrap_err(bad) == ERR_TIMEOUT);
    EXPECT(result_Level_Error_unwrap(result_Level_Error_or_else(bad, [](Error) { return result_Level_Error_ok(Level::low); })) == Level::low);
    EXPECT(result_cstring_Level_unwrap_err(result_cstring_Level_err(Level::low)) == Level::low);
    EXPECT(result_Id_Error_unwrap(result_Id_Error_ok(Id(4))).value() == 4);
    EXPECT(result_Id_Error_unwrap_err(result_Id_Error_err(ERR_EMPTY)) == ERR_EMPTY);
    EXPECT(result_int_Id_unwrap_err(result_int_Id_err(Id(6))).value() == 6);
    EXPECT(result__Bool_Error_unwrap(result__Bool_Error_ok(true)));
    EXPECT(result_bool_Error_is_err(result__Bool_Error_err(ERR_IO_FAILED)));   /* log.h's name for the same type */
    EXPECT(strcmp(error_message(static_cast<Error>(5000)), "Unknown error") == 0);   /* a value here too */
}

/* ── Views ───────────────────────────────────────────────────────────────── */

static void test_views(void)
{
    u8 raw[4] = { 1, 2, 3, 4 };
    bytes_t b = bytes_from(raw, sizeof(raw));
    EXPECT(bytes_skip(b, 1u).ptr == raw + 1 && bytes_as_const(b).len == 4u);
    EXPECT(bytes_empty().ptr == nullptr && str_is_empty(str_empty()));

    str_t s = str_from_cstr("key=value");
    const usize at = option_usize_unwrap(str_find_char(s, '='));
    EXPECT(str_equal(str_take(s, at), str_from_cstr("key")));

    str_t parts[4];
    result_usize_Error n = str_split(str_from_cstr("a,b,c"), ',', parts, 4u);
    EXPECT(result_usize_Error_unwrap(n) == 3u && str_equal(parts[2], str_from_cstr("c")));

#ifndef CANON_CPP_NO_STD
    /* from C++'s owners, and back */
    std::string owner = "canon";
    str_t view = str_from(owner.data(), owner.size());
    EXPECT(str_equal(view, str_from_cstr("canon")));
    EXPECT(std::string(view.ptr, view.len) == owner);
    std::string_view sv(view.ptr, view.len);
    EXPECT(sv.substr(1) == "anon");

    std::vector<Id> ids;
    for (int i = 0; i < 3; i++) { ids.push_back(Id(i)); }
    slice_Id all = slice_Id_from(ids.data(), ids.size());
    EXPECT(slice_Id_len(all) == 3u && slice_Id_last(all)->value() == 2);
    borrowed_slice_Id lent = borrowed_slice_Id_from(all, &ids);
    EXPECT(borrowed_slice_Id_at(&lent, 1u)->value() == 1);
#endif
}

/* ── Containers ──────────────────────────────────────────────────────────── */

static void test_vec(void)
{
    int storage[8] = {};
    vec_int v = vec_int_init(storage, 8u);
    EXPECT(result__Bool_Error_is_ok(vec_int_push(&v, 3)));
    EXPECT(result__Bool_Error_is_ok(vec_int_extend_from_range(&v, range_upto(3))));
    EXPECT(vec_int_len(&v) == 4u && option_int_unwrap(vec_int_pop_option(&v)) == 2);
    EXPECT(slice_int_len(vec_int_as_slice(&v)) == 3u);
    EXPECT(option_int_is_none(vec_int_remove_option(&v, 7u)));

    char text[32] = {};
    StringBuf sb;
    stringbuf_init_buffer(&sb, text, sizeof(text));
    EXPECT(vec_int_to_stringbuf(&v, &sb, "%d"));
    EXPECT(stringbuf_len(&sb) > 0u);
    stringbuf_close(&sb);

    Id ids[2];
    vec_Id w = vec_Id_init(ids, 2u);
    EXPECT(vec_Id_try_push(&w, Id(1)) && vec_Id_try_push(&w, Id(2)) && !vec_Id_try_push(&w, Id(3)));
    EXPECT(option_Id_unwrap(vec_Id_get_option(&w, 1u)).value() == 2);

    /* too large a capacity gives the empty vector, a value of zeros */
    vec_int none = vec_int_init(storage, CANON_VEC_MAX_CAPACITY);
    EXPECT(vec_int_capacity(&none) == 0u);
}

static void test_other_containers(void)
{
    Id frames[2];
    stack_Id s;
    stack_Id_init(&s, frames, 2u);
    EXPECT(stack_Id_try_push(&s, Id(5)));
    EXPECT(option_Id_unwrap(stack_Id_peek_option(&s)).value() == 5);

    Level slots[2] = {};
    queue_Level q;
    queue_Level_init(&q, slots, 2u);
    EXPECT(result__Bool_Error_is_ok(queue_Level_enqueue(&q, Level::low)));
    EXPECT(option_Level_unwrap(queue_Level_dequeue_option(&q)) == Level::low);
    EXPECT(option_Level_is_none(queue_Level_dequeue_option(&q)));

    array_Color_4 a = array_Color_4_zero();
    EXPECT(static_cast<int>(a.items[3]) == 0);
    array_Color_4_fill_all(&a, COLOR_BLUE);
    int blue = 0;
    ARRAY_FOR(Color, 4, &a, i) { blue += (a.items[i] == COLOR_BLUE) ? 1 : 0; }
    EXPECT(blue == 4);

    Id heap[4];
    pq_Id h;
    pq_Id_init(&h, heap, 4u, [](const void* x, const void* y, void*) {
        return static_cast<const Id*>(x)->value() - static_cast<const Id*>(y)->value();
    }, nullptr);
    EXPECT(pq_Id_push(&h, Id(2)) && pq_Id_push(&h, Id(9)) && pq_Id_push(&h, Id(4)));
    const int first = option_Id_unwrap(pq_Id_pop_option(&h)).value();
    EXPECT(first == 9 || first == 2);

    dynvec_Id d = dynvec_Id_init();
    for (int i = 0; i < 20; i++) { EXPECT(dynvec_Id_push(&d, Id(i))); }
    EXPECT(dynvec_Id_insert(&d, 0u, Id(-1)) && dynvec_Id_extend(&d, frames, 1u));
    EXPECT(dynvec_Id_len(&d) == 22u && dynvec_Id_last(&d)->value() == 5);
    dynvec_Id_free(&d);

    smallvec_Color c = smallvec_Color_init();
    EXPECT(smallvec_Color_push(&c, COLOR_RED) && smallvec_Color_push(&c, COLOR_GREEN));
    EXPECT(smallvec_Color_using_inline(&c) && smallvec_Color_push(&c, COLOR_BLUE) && !smallvec_Color_using_inline(&c));
    smallvec_Color_free(&c);

    DynString t = dynstring_from("C");
    EXPECT(dynstring_append(&t, "++") && strcmp(dynstring_str(&t), "C++") == 0);
    dynstring_free(&t);

    level_map_slot table[8] = {};
    level_map m;
    const Level key = Level::high;
    const Id val(11);
    EXPECT(result__Bool_Error_is_ok(level_map_init(&m, bytes_from(table, sizeof(table)), 8u, nullptr)));
    EXPECT(result__Bool_Error_is_ok(level_map_insert(&m, &key, &val)));
    EXPECT(option_level_map_val_t_unwrap(level_map_get(&m, &key)).value() == 11);
}

/* ── What another C++ file defines ───────────────────────────────────────── */

static void test_other_file(void)
{
    Id slots[2];
    queue_Id q;
    queue_Id_init(&q, slots, 2u);
    EXPECT(result__Bool_Error_is_ok(queue_Id_enqueue(&q, Id(8))));
    EXPECT(option_Id_unwrap(queue_Id_dequeue_option(&q)).value() == 8);
    EXPECT(result_Id_Level_unwrap(result_Id_Level_ok(Id(2))).value() == 2);
    EXPECT(result_Id_Level_unwrap_err(result_Id_Level_err(Level::high)) == Level::high);

    id_map_slot table[8] = {};
    id_map m;
    const Id key(12);
    const Id val(13);
    EXPECT(result__Bool_Error_is_ok(id_map_init(&m, bytes_from(table, sizeof(table)), 8u, nullptr)));
    EXPECT(result__Bool_Error_is_ok(id_map_insert(&m, &key, &val)));
    EXPECT(option_id_map_val_t_unwrap(id_map_get(&m, &key)).value() == 13);
}

/* ── Loops, and the end of a scope ───────────────────────────────────────── */

static void test_loops(void)
{
    int i = 0;
    int sum = 0;
    RANGE_FOR(i, range_from_to(1, 5)) { sum += i; }
    EXPECT(sum == 10);

    /* What may count need not be a name: an element, what a pointer points
       to, a member, a reference (VERIFY-385: refused, a cast to int&) */
    int   pair[2] = { 0, 0 };
    int*  p       = &pair[1];
    int&  ref     = i;
    Point point{};
    sum = 0;
    RANGE_FOR(pair[0], range_from_to(1, 5)) { sum += pair[0]; }
    RANGE_FOR(*p, range_from_to(1, 5)) { sum += pair[1]; }
    RANGE_FOR(point.x, range_from_to(1, 5)) { sum += point.x; }
    RANGE_FOR(ref, range_from_to(1, 5)) { sum += i; }
    EXPECT(sum == 40);

    u64 words[BITSET_WORD_COUNT(70)] = {};
    Bitset bits;
    bitset_init(&bits, words, 70u);
    bitset_set(&bits, 3u);
    bitset_set(&bits, 69u);
    usize total = 0;
    BITSET_FOR_EACH(&bits, at) { total += at; }
    EXPECT(total == 72u);

    int closed = 0;
    DEFER(closed++) { EXPECT(closed == 0); }
    EXPECT(closed == 1);
}

/* ── Algorithms ──────────────────────────────────────────────────────────── */

static int by_value(const void* a, const void* b, void*)
{
    const int x = *static_cast<const int*>(a);
    const int y = *static_cast<const int*>(b);
    return (x > y) - (x < y);
}

static void test_algorithms(void)
{
    int data[8] = { 5, 3, 8, 3, 1, 8, 2, 5 };
    int spare[8] = {};
    slice_int s = slice_int_from(data, 8u);
    algo_sort_slice_int(s, by_value, nullptr, spare, 8u);
    EXPECT(algo_is_sorted_slice_int(s, by_value, nullptr));
    s.len = algo_unique_slice_int(s, by_value, nullptr);
    EXPECT(s.len == 5u);

    const int eight = 8;
    EXPECT(option_usize_unwrap(algo_find_sorted_slice_int(s, &eight, by_value, nullptr)) == 4u);

    /* what a lambda would capture goes through ctx */
    int limit = 3;
    auto above = [](const void* e, void* ctx) { return *static_cast<const int*>(e) > *static_cast<int*>(ctx); };
    EXPECT(option_int_unwrap(algo_find_slice_int(s, above, &limit)) == 5);
    EXPECT(algo_any_slice_int(s, above, &limit) && !algo_all_slice_int(s, above, &limit));
    int kept[8] = {};
    EXPECT(algo_filter_slice_int(kept, 8u, s, above, &limit) == 2u && kept[1] == 8);

    int sum = 0;
    algo_fold_slice_int(&sum, s, [](void* acc, const int* e, void*) { *static_cast<int*>(acc) += *e; }, nullptr);
    EXPECT(sum == 19);

    f64 halves[8] = {};
    algo_map_slice_int_f64(slice_f64_from(halves, 5u), s, [](f64* out, const int* in, void*) { *out = *in / 2.0; }, nullptr);
    EXPECT(halves[4] == 4.0);
    algo_map_inplace_slice_int(s, [](int* e, void*) { *e = -*e; }, nullptr);
    algo_reverse_slice_int(s);
    EXPECT(data[0] == -8 && data[4] == -1);
    EXPECT(ALGO_IS_SORTED_TYPED(data, 5u, int, by_value, nullptr));
}

/* ── Memory ──────────────────────────────────────────────────────────────── */

static void test_memory(void)
{
    alignas(16) u8 block[512] = {};
    Arena arena;
    arena_init(&arena, block, sizeof(block));
    int* numbers = arena_alloc_array_zero(&arena, int, 4u);
    EXPECT(numbers != nullptr && numbers[3] == 0);
    Point* p = arena_alloc_type(&arena, Point);
    EXPECT(p != nullptr && ptr_is_aligned(p, alignof(Point)));

    InternPool names;
    EXPECT(intern_pool_init(&names, &arena, 4u));
    str_t a = result_str_t_Error_unwrap(intern_string(&names, str_from_cstr("name")));
    str_t b = result_str_t_Error_unwrap(intern_string(&names, str_from_cstr("name")));
    EXPECT(a.ptr == b.ptr);

    int ended = 0;
    Region r;
    region_begin(&r);
    EXPECT(region_register(&r, [](void* ctx) { ++*static_cast<int*>(ctx); }, &ended));
    region_end(&r);
    EXPECT(ended == 1 && !region_is_open(&r));

    const Id id(3);
    borrowed_Id lent = borrowed_Id_from(&id);
    EXPECT(borrowed_Id_get(&lent)->value() == 3);
}

/* ── util/ and the primitives ────────────────────────────────────────────── */

static void test_util(void)
{
    u32 total = 0;
    EXPECT(checked_add_u32(2u, 3u, &total) && total == 5u);
    EXPECT(!checked_add_u32(CANON_U32_MAX, 1u, &total));
    EXPECT(saturating_add_u8(250u, 10u) == CANON_U8_MAX);
    EXPECT(bits_popcount(0xF0u) == 4);

    const u8 check[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    EXPECT(crc16_xmodem(check, sizeof(check)) == 0x31C3u);

    Random rng;
    random_seed(&rng, 42u, 54u);
    EXPECT(random_u32(&rng) == 0xA15C02B7u);   /* PCG32's first value for this seed */

    EXPECT(!file_exists("no such file, unless a test makes it"));

    Diag d = diag_init();
    DIAG_PUSH(&d, ERR_IO_FAILED, "read");
    EXPECT(diag_has_error(&d) && diag_latest_code(&d) == ERR_IO_FAILED);
}

/* ── Contracts ───────────────────────────────────────────────────────────── */

#if defined(__cpp_exceptions) && !defined(CANON_CPP_NO_STD) && !defined(CANON_NO_REQUIRE)
struct ContractFailure { const char* message; };

[[noreturn]] static void throwing(const char*, int, const char*, const char*, const char* message)
{
    throw ContractFailure{ message };
}

static void test_contracts(void)
{
    /* A handler may not return; one that throws does not. The exception
     * passes through the library's functions, C++ in this file. */
    static volatile usize beyond = 9u;
    const char* caught = "";
    contract_set_handler(throwing);
    try {
        (void)range_make(0, 1, CANON_ISIZE_MIN + static_cast<isize>(beyond) - 9);
    } catch (const ContractFailure& f) {
        caught = f.message;
    }
    contract_set_handler(nullptr);
    EXPECT(strncmp(caught, "range_make", 10u) == 0);
}
#else
static void test_contracts(void) {}
#endif

/* ── The macros that need GNU C's statement expressions ──────────────────── */

#if defined(__GNUC__) && !defined(CANON_NO_GNU_EXTENSIONS)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"   /* the extension itself, as in C */
#ifdef __clang__
#pragma clang diagnostic ignored "-Wgnu-statement-expression"
#endif
static result_Point_Error moved_right(result_Point_Error r)
{
    Point p = TRY_UNWRAP(Point, Error, r);
    p.x += 1;
    return result_Point_Error_ok(p);
}

static int plus_one(option_int o) { return TRY_SOME(int, o, -1) + 1; }

static void test_gnu_macros(void)
{
    const Point p = { 1, 2 };
    EXPECT(result_Point_Error_unwrap(moved_right(result_Point_Error_ok(p))).x == 2);
    EXPECT(result_Point_Error_is_err(moved_right(result_Point_Error_err(ERR_IO_FAILED))));
    EXPECT(plus_one(option_int_some(1)) == 2 && plus_one(option_int_none()) == -1);
    EXPECT(UNWRAP_OR_DEFAULT(int, option_int_none(), 7) == 7);
    EXPECT(UNWRAP_OR(Point, Error, result_Point_Error_err(ERR_IO_FAILED), p).y == 2);
}
#pragma GCC diagnostic pop
#else
static void test_gnu_macros(void) {}
#endif

/* ── The C file ──────────────────────────────────────────────────────────── */

static Point exchanged(Point p) { return Point{ p.y, p.x }; }

option_int cpp_option_int(option_int o) { return option_int_map(o, [](int v) { return v + 1; }); }
option_f64 cpp_option_f64(option_f64 o) { return option_f64_map(o, [](f64 v) { return 2.0 * v; }); }
option_Point cpp_option_point(option_Point o) { return option_Point_map(o, exchanged); }
option_Triple cpp_option_triple(option_Triple o) { return option_Triple_map(o, [](Triple t) { return Triple{ t.c, t.b, t.a }; }); }
option_Color cpp_option_color(option_Color o) { return option_Color_map(o, [](Color c) { return c == COLOR_RED ? COLOR_BLUE : c; }); }
result_Point_Error cpp_result_point(result_Point_Error r) { return result_Point_Error_map(r, exchanged); }
result__Bool_Error cpp_result_bool(result__Bool_Error r) { return result__Bool_Error_map(r, [](bool b) { return !b; }); }
str_t cpp_str(str_t s) { return str_skip(s, 1u); }
range cpp_range(range r) { (void)range_next(&r); return r; }

static void test_c_file(void)
{
    Layout here[LAYOUTS];
    Layout there[LAYOUTS];
    EXPECT(layouts_here(here) == static_cast<usize>(LAYOUTS));
    EXPECT(c_layouts(there) == static_cast<usize>(LAYOUTS));
    EXPECT(memcmp(here, there, sizeof(here)) == 0);

    EXPECT(option_int_unwrap(c_option_int(option_int_some(41))) == 42 && option_int_is_none(c_option_int(option_int_none())));
    EXPECT(option_f64_unwrap(c_option_f64(option_f64_some(1.5))) == 3.0);
    EXPECT(option_Point_unwrap(c_option_point(option_Point_some(Point{ 3, 4 }))).x == 4);
    EXPECT(option_Triple_unwrap(c_option_triple(option_Triple_some(Triple{ 1.0, 2.0, 3.0 }))).a == 3.0);
    EXPECT(option_Color_unwrap(c_option_color(option_Color_some(COLOR_RED))) == COLOR_BLUE);
    EXPECT(result_Point_Error_unwrap(c_result_point(result_Point_Error_ok(Point{ 3, 4 }))).y == 3);
    EXPECT(result_Point_Error_unwrap_err(c_result_point(result_Point_Error_err(ERR_TIMEOUT))) == ERR_TIMEOUT);
    EXPECT(result__Bool_Error_unwrap(c_result_bool(result__Bool_Error_ok(false))));
    EXPECT(str_equal(c_str(str_from_cstr("canon")), str_from_cstr("anon")));

    u8 raw[3] = { 7, 8, 9 };
    EXPECT(c_bytes(bytes_from(raw, sizeof(raw))).ptr == raw + 1);
    Point points[2] = { { 1, 2 }, { 3, 4 } };
    EXPECT(slice_Point_first(c_slice(slice_Point_from(points, 2u)))->y == 4);
    range r = c_range(range_make(0, 10, 5));
    EXPECT(range_len(&r) == 1u);
    EXPECT(c_owned(owned_Point_wrap(points)) == points);
    EXPECT(c_calls_cpp() == 0);

    /* an arena both files allocate from */
    alignas(16) u8 block[128] = {};
    Arena arena;
    arena_init(&arena, block, sizeof(block));
    EXPECT(c_arena_take(&arena, 16u) == block && arena_alloc(&arena, 16u) != nullptr && arena_used(&arena) == 32u);

    /* a container C++ declares and C defines */
    vec_Point v = vec_Point_init(points, 2u);
    EXPECT(vec_Point_try_push(&v, Point{ 9, 9 }) && vec_Point_len(&v) == 1u && points[0].x == 9);
    EXPECT(option_Point_is_none(vec_Point_get_option(&v, 5u)));
}

#ifndef CANON_NO_REQUIRE
/* One handler for the whole program: C++ installs it, C's contract calls it. */
static const char* volatile g_message = "";

static void jumping(const char*, int, const char*, const char*, const char* message)
{
    g_message = message;
    c_come_back();
}

static void test_c_contract(void)
{
    contract_set_handler(jumping);
    const bool came_back = c_contract_that_fails(1);
    contract_set_handler(nullptr);
    EXPECT(came_back && strcmp(g_message, "the C file's contract") == 0);
}
#else
static void test_c_contract(void) {}
#endif

/* ── Main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    test_options();
    test_results();
    test_views();
    test_vec();
    test_other_containers();
    test_other_file();
    test_loops();
    test_algorithms();
    test_memory();
    test_util();
    test_contracts();
    test_gnu_macros();
    test_c_file();
    test_c_contract();

    if (g_failed > 0) {
        fprintf(stderr, "cpp_test: %d assertion(s) failed\n", g_failed);
        return 1;
    }
#ifdef _MSVC_LANG   /* Visual C++ keeps __cplusplus at 199711 without /Zc:__cplusplus */
    printf("OK  cpp_test  (all assertions passed; __cplusplus %ld)\n", static_cast<long>(_MSVC_LANG));
#else
    printf("OK  cpp_test  (all assertions passed; __cplusplus %ld)\n", static_cast<long>(__cplusplus));
#endif
    return 0;
}
