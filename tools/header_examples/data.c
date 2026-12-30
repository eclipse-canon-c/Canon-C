/* data.c -- the setups of data/'s examples: tools/header_examples/examples.py says how they are read. */

// header: data/array.h
// block: 1
// holds: val == 42 && option_int_unwrap(opt) == 42 && option_int_is_none(oob) && sv.len == 8 && a.items[3] == 0
// block: 2
// holds: a.items[0] == 0 && a.items[1] == 2 && a.items[2] == 4 && a.items[3] == 6
CANON_OPTION(int)
DEFINE_SLICE(int)
// block: 3
// in: array_int_8 a = array_int_8_zero(); array_int_8_set(&a, 7, 21);
// holds: a.items[7] == 42
CANON_OPTION(int)
DEFINE_SLICE(int)
DEFINE_ARRAY(int, 8)

// header: data/bitset.h
// block: 1
// in: static u8 memory[1024]; Arena arena; arena_init(&arena, memory, sizeof(memory));
// holds: v && n == 2 && option_usize_unwrap(f) == 42 && raw == 42 && bitset_count(&bs2) == 0
#include "core/arena.h"
// block: 2
// in: u64 words[4]; Bitset bs; bitset_init(&bs, words, 200); bitset_set(&bs, 42); bitset_set(&bs, 199);
// block: 3
// in: u64 words[4]; Bitset bs; bitset_init(&bs, words, 200); bitset_set(&bs, 42); bitset_set(&bs, 199);
// holds: option_usize_is_none(cur)
// block: 4
// in: u64 words[4]; Bitset bs; bitset_init(&bs, words, 200); bitset_set(&bs, 42); bitset_set(&bs, 199);

// header: data/convenience/dynstring.h
// block: 1
// in: const char* name = "Canon";

// header: data/convenience/dynvec.h
// block: 1
// holds: val == 30

// header: data/convenience/smallvec.h
// block: 1
// in: arena_init(&my_arena, memory, sizeof(memory));
// holds: smallvec_int_len(&a) == 1
#include "core/arena.h"
static u8 memory[1024];
static Arena my_arena;

// header: data/deque/deque.h
// block: 1
// holds: option_int_unwrap(front) == 42 && option_int_unwrap(back) == 3 && deque_int_is_full(&d)
static int sensor_reading = 3;
static int left = 100;
static bool has_data(void) { return left > 0; }
static int next_value(void) { return left--; }
// block: 2
// in: Task buf[2]; deque_Task d; deque_Task_init(&d, buf, 2);
// in: Task t = {5}; (void)deque_Task_push_back(&d, t);
// holds: option_Task_unwrap(deque_Task_pop_front_option(&d)).id == 5

// header: data/deque/deque_decl.h
// block: 3
// flags: -std=c11
// the program's own typedef of cstr comes first here, a second time in the block
#include "semantics/option/option_decl.h"
typedef const char* cstr;
DECLARE_OPTION_ALL(extern, cstr)

// header: data/deque/deque_defn.h
// block: 1
// holds: deque_int_len(&d) == 1
// block: 2
// in: Task buf[2]; deque_Task d; deque_Task_init(&d, buf, 2);
// in: Task t = {5}; (void)deque_Task_push_back(&d, t);
// holds: option_Task_unwrap(deque_Task_pop_front_option(&d)).id == 5
// block: 3
#include "semantics/option/option.h"

// header: data/deque/deque_mangle.h
// block: 1
// in: int buf[64]; myproject_deque_int d; deque_int_init(&d, buf, 64);
// holds: deque_int_is_empty(&d)

// header: data/hashmap/hashmap.h
// block: 1
// in: u64 a = 0, b = 7;
// holds: hash_u64(&a, NULL) == 1 && hash_u64(&b, NULL) != 0 && eq_u64(&b, &b, NULL) && !eq_u64(&a, &b, NULL)
#include "core/primitives/types.h"
#include <stdbool.h>
/*@FILE@*/
// block: 2
// with: 1
// holds: hashmap_buffer_size(8) == 8 * sizeof(hashmap_slot)
#include "core/primitives/types.h"
#include <stdbool.h>
/*@FILE@*/
// block: 3
// with: 1
// with: 2
// holds: result__Bool_Error_is_ok(ins) && result__Bool_Error_unwrap(ins)
// holds: option_hashmap_val_t_unwrap(found) == 100 && result_hashmap_val_t_Error_unwrap(rem) == 100
// holds: hashmap_len(&map) == 0
#include "core/primitives/types.h"
#include <stdbool.h>
/*@FILE@*/
// block: 4
// in: u64 k = 7; str_t s = str_from_cstr("a"); static hashmap_slot slots[8]; hashmap m; const void* p = &k; int one = 1;
// in: (void)hashmap_init(&m, bytes_from(slots, sizeof(slots)), 8, NULL); (void)hashmap_insert(&m, &p, &one);
// holds: hash_u64(&k, NULL) != 0 && hash_str(&s, NULL) != 0 && hashmap_len(&m) == 1
#include "core/slice.h"
#include <stdbool.h>
#include <stdint.h>
/*@FILE@*/
static bool eq_ptr(const void* const* a, const void* const* b, void* ctx) { (void)ctx; return *a == *b; }
#define HASHMAP_KEY_TYPE const void*
#define HASHMAP_VAL_TYPE int
#define HASHMAP_HASH_FN hash_ptr
#define HASHMAP_EQ_FN eq_ptr
#include "data/hashmap/hashmap.h"
// block: 5
// with: 4
// in: static map_u64_int_slot s1[8]; map_u64_int m1; static map_str_u32_slot s2[8]; map_str_u32 m2;
// in: (void)map_u64_int_init(&m1, bytes_from(s1, sizeof(s1)), 8, NULL);
// in: (void)map_str_u32_init(&m2, bytes_from(s2, sizeof(s2)), 8, NULL);
// in: option_map_str_u32_val_t none = map_str_u32_get(&m2, &(str_t){"a", 1});
// in: result_map_str_u32_val_t_Error gone = map_str_u32_remove(&m2, &(str_t){"a", 1});
// holds: map_u64_int_len(&m1) == 0 && option_map_str_u32_val_t_is_none(none) && result_map_str_u32_val_t_Error_is_err(gone)
#include "core/slice.h"
#include <stdbool.h>
#include <stdint.h>
static bool eq_u64(const u64* a, const u64* b, void* ctx) { (void)ctx; return *a == *b; }
static bool eq_str(const str_t* a, const str_t* b, void* ctx) { (void)ctx; return str_equal(*a, *b); }
/*@FILE@*/

// header: data/hashmap/hashmap_decl.h
// block: 1
// compiled: the functions that it declares are in another file
#include "core/primitives/types.h"
#include <stdbool.h>
u64 hash_u64(const u64* k, void* ctx);
bool eq_u64(const u64* a, const u64* b, void* ctx);
/*@FILE@*/
// block: 2
// flags: -Wno-return-type
// the block leaves out the two functions' bodies
// compiled: as said
#include "core/primitives/types.h"
#include <stdbool.h>
/*@FILE@*/

// header: data/hashmap/hashmap_defn.h
// block: 1
// in: static map_u64_int_slot slots[8]; map_u64_int m; u64 key = 3; int val = 4;
// in: (void)map_u64_int_init(&m, bytes_from(slots, sizeof(slots)), 8, NULL); (void)map_u64_int_insert(&m, &key, &val);
// holds: *map_u64_int_get_or_null(&m, &key) == 4
#include "core/primitives/types.h"
#include <stdbool.h>
/*@FILE@*/

// header: data/hashmap/hashmap_fmt.h
// block: 1
// in: static hashmap_slot slots[8]; hashmap my_map; u64 key = 3; int val = 4;
// in: (void)hashmap_init(&my_map, bytes_from(slots, sizeof(slots)), 8, NULL); (void)hashmap_insert(&my_map, &key, &val);
// holds: strstr(stringbuf_str(&sb), "3") != NULL && strstr(stringbuf_str(&sb), "4") != NULL
#include "core/primitives/types.h"
#include <stdbool.h>
#include <string.h>
static u64 hash_u64(const u64* k, void* ctx) { (void)ctx; return *k != 0 ? *k : 1; }
static bool eq_u64(const u64* a, const u64* b, void* ctx) { (void)ctx; return *a == *b; }
/*@FILE@*/

// header: data/hashmap/hashmap_mangle.h
// block: 1
// in: static table_str_u32_slot slots[8]; table_str_u32 t; str_t key = str_from_cstr("a"); u32 val = 4;
// in: (void)table_str_u32_init(&t, bytes_from(slots, sizeof(slots)), 8, NULL); (void)table_str_u32_insert(&t, &key, &val);
// holds: *table_str_u32_get_or_null(&t, &key) == 4
#include "core/slice.h"
#include <stdbool.h>
static u64 hash_str(const str_t* s, void* ctx) { (void)ctx; return s->len + 1; }
static bool eq_str(const str_t* a, const str_t* b, void* ctx) { (void)ctx; return str_equal(*a, *b); }
#define HASHMAP_KEY_TYPE str_t
#define HASHMAP_VAL_TYPE u32
#define HASHMAP_HASH_FN hash_str
#define HASHMAP_EQ_FN eq_str
/*@FILE@*/

// header: data/hashmap/hashmap_range.h
// block: 1
// in: static hashmap_slot slots[8]; hashmap my_map; u64 key = 3; int val = 4;
// in: (void)hashmap_init(&my_map, bytes_from(slots, sizeof(slots)), 8, NULL); (void)hashmap_insert(&my_map, &key, &val);
// holds: result__Bool_Error_is_ok(r) && result__Bool_Error_is_ok(r2)
// holds: vec_u64_len(&keys) == 1 && key_buf[0] == 3 && vec_int_len(&vals) == 1 && val_buf[0] == 4
#include "core/primitives/types.h"
#include <stdbool.h>
static u64 hash_u64(const u64* k, void* ctx) { (void)ctx; return *k != 0 ? *k : 1; }
static bool eq_u64(const u64* a, const u64* b, void* ctx) { (void)ctx; return *a == *b; }
/*@FILE@*/

// header: data/priority_queue.h
// block: 1
// holds: option_int_unwrap(top) == 7 && pq_int_len(&h) == 1
// block: 2
// holds: option_int_unwrap(top) == 7 && pq_int_len(&h) == 1

// header: data/queue.h
// block: 1
// holds: val == 10 && option_int_unwrap(next) == 20 && option_int_unwrap(front) == 42
static int sensor_reading = 3;
// block: 2
// in: Task buf[2]; queue_Task q; queue_Task_init(&q, buf, 2);
// in: Task t = {5}; (void)queue_Task_enqueue(&q, t);
// holds: option_Task_unwrap(queue_Task_dequeue_option(&q)).id == 5
// block: 3
// in: Task buf[2]; queue_Task q; queue_Task_init(&q, buf, 2);
// in: Task t = {5}; (void)queue_Task_enqueue(&q, t);
// holds: option_Task_unwrap(queue_Task_dequeue_option(&q)).id == 5

// header: data/range.h
// block: 1
// holds: i == 9 && range_len(&r) == 0 && count == 1000
// then: free(arr);
#include <stdlib.h>
// block: 2
// holds: val == 5
// block: 4
// holds: i == 9

// header: data/stack.h
// block: 1
// holds: val == 20 && option_int_unwrap(top) == 7 && option_int_unwrap(peek) == 42
static int frame = 7;
// block: 2
// in: Task buf[2]; stack_Task s; stack_Task_init(&s, buf, 2);
// in: Task t = {5}; (void)stack_Task_push(&s, t);
// holds: option_Task_unwrap(stack_Task_pop_option(&s)).id == 5

// header: data/stringbuf.h
// block: 1
// in: static u8 memory[4096]; Arena arena; arena_init(&arena, memory, sizeof(memory));
// in: const char* name = "Canon"; const char* filename = "notes";
// holds: strcmp(sv.ptr, "Hello, Canon!") == 0 && sv.len == 13 && bv.len == 13
// holds: strcmp(stringbuf_str(&path), "/home/user/notes") == 0
#include "core/arena.h"
#include <string.h>
// block: 2
// in: char text[32]; StringBuf sb; stringbuf_init_buffer(&sb, text, sizeof(text)); int x = 1, y = 2;
// holds: strcmp(stringbuf_str(&sb), "x=1 y=2") == 0
#include <string.h>

// header: data/vec/vec.h
// block: 1
// in: static u8 memory[1024]; Arena arena; arena_init(&arena, memory, sizeof(memory));
// holds: sv.len == 2 && sv.ptr == buf && bv.len == 2 * sizeof(int) && vec_int_len(&a) == 1
#include "core/arena.h"
// block: 2
// in: Task buf[2]; vec_Task v = vec_Task_init(buf, 2);
// in: Task t = {5}; (void)vec_Task_push(&v, t);
// holds: option_Task_unwrap(vec_Task_pop_option(&v)).id == 5
// block: 4
// holds: sv.ptr == buf && sv.len == 3 && val == 2 && bv.len == 3 * sizeof(int)
#include "semantics/option/option.h"
CANON_OPTION(int)

// header: data/vec/vec_decl.h
// block: 3
// flags: -std=c11
// the program's own typedef of cstr comes first here, a second time in the block
#include "semantics/option/option_decl.h"
typedef const char* cstr;
DECLARE_OPTION_ALL(extern, cstr)

// header: data/vec/vec_defn.h
// block: 1
// holds: vec_int_len(&v) == 1 && buf[0] == 42
// block: 2
// in: Task buf[2]; vec_Task v = vec_Task_init(buf, 2);
// in: Task t = {5}; (void)vec_Task_push(&v, t);
// holds: option_Task_unwrap(vec_Task_pop_option(&v)).id == 5
// block: 3
#include "semantics/option/option.h"
// block: 4
// in: void* buf[64]; vec_voidptr v = vec_voidptr_init(buf, 64);
// holds: vec_voidptr_is_empty(&v)
#include "semantics/option/option.h"

// header: data/vec/vec_fmt.h
// block: 1
// holds: ok && strcmp(stringbuf_str(&sb), "1 2 3 4 [1][2][3][4]") == 0
#include <string.h>
// block: 4
#include "semantics/option/option.h"
#include "data/vec/vec.h"
CANON_OPTION(int)

// header: data/vec/vec_impl.h
// block: 34
// in: int buf[4]; vec_int v = vec_int_init(buf, 4); (void)vec_int_push(&v, 1); (void)vec_int_push(&v, 2);
// holds: val == 2
#include "semantics/option/option.h"
#include "data/vec/vec.h"
CANON_OPTION(int)
DEFINE_VEC(static inline, int)
/*@FILE@*/

// header: data/vec/vec_mangle.h
// block: 1
// in: int buf[64]; my_int_vec v = vec_int_init(buf, 64);
// holds: vec_int_is_empty(&v)
// block: 2
// in: int buf[64]; myproject_vec_int v = vec_int_init(buf, 64); myproject_vec_int_iter it = vec_int_iter_init(&v);
// in: myproject_vec_int_slice part = vec_int_slice_init(&v, 0, 0);
// holds: vec_int_is_empty(&v) && it.index == 0 && part.len == 0
/*@FILE@*/
#include "semantics/option/option.h"
#include "data/vec/vec_defn.h"
CANON_OPTION(int)
DEFINE_VEC(static inline, int)

// header: data/vec/vec_range.h
// block: 1
// holds: result__Bool_Error_is_ok(res) && vec_int_len(&v) == 22 && buf[9] == 9 && buf[10] == 5 && buf[14] == 1
// holds: buf[15] == 0 && buf[21] == 18
// block: 3
#include "semantics/option/option.h"
#include "data/vec/vec.h"
CANON_OPTION(int)
