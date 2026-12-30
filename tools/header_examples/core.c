/* core.c -- the setups of core/'s examples: tools/header_examples/examples.py says how they are read. */

// header: core/memory.h
// block: 1
// in: usize user_count = 4;
// then: mem_free(arr);
typedef struct { int a; double b; } MyStruct;
enum { ERROR_ALLOC = 1 };

// header: core/ownership.h
// block: 1
typedef struct Session Session;
#include "core/ownership.h"
#include "core/primitives/types.h"
/*@FILE@*/

// header: core/primitives/checked.h
// block: 1
// in: struct { usize offset; } a = {0}, *arena = &a;
// holds: arena->offset == 1536
enum { ERROR_OVERFLOW = 1 };
static int result_err(int e) { return e; }
// block: 2
// in: usize capacity = 10, used = 4;
// holds: remaining == 6
enum { ERROR_UNDERFLOW = 1 };
// block: 3
// holds: buffer != NULL && total_bytes == 1000 * sizeof(struct Item)
// then: free(buffer);
#include <stdlib.h>
struct Item { int a; };
enum { ERROR_ALLOCATION_TOO_LARGE = 1 };
static int result_err(int e) { return e; }
// block: 4
// in: usize total_bytes = 100, count = 8;
// holds: bytes_per_item == 12
enum { ERROR_DIV_BY_ZERO = 1 };
static int result_err(int e) { return e; }
// block: 5
// in: isize numerator = -7, divisor = 2;
// holds: quotient == -3
enum { ERROR_DIV_INVALID = 1 };
static int result_err(int e) { return e; }

// header: core/primitives/compare.h
// block: 2
#include <math.h>
// block: 3
#include <math.h>

// header: core/primitives/contract.h
// block: 1
// flags: -Wno-return-type
// its main is example_main here, which C does not let end without a return
#include "core/primitives/contract.h"
#include <stdlib.h>
#define log_fatal(...) (void)fprintf(stderr, __VA_ARGS__)
static void cleanup_and_exit(int status) { exit(status); }
#define main example_main
/*@FILE@*/
#undef main
// block: 2
// flags: -Wno-return-type
// the block leaves out the allocation, and what it returns
#include "core/primitives/types.h"
typedef struct { usize offset; } Arena;
// block: 3
// in: struct { usize len; } a = {3}, *vec = &a; usize index = 2;
#include "core/primitives/types.h"
// block: 4
// in: Pool pool = {1}; pool_release(&pool, &pool);
#include "core/primitives/types.h"
typedef struct { usize used; } Pool;
// block: 5
// in: int state = STATE_RUNNING;
enum { STATE_INIT, STATE_RUNNING, STATE_STOPPED };
static int init_handler(void) { return 1; }
static int run_handler(void) { return 0; }
static int stop_handler(void) { return 1; }
// block: 6
// in: int config_parse_failed = 0;
// block: 7
typedef struct { char bytes[64]; } Header;
#define BUFFER_SIZE 1024

// header: core/primitives/ptr.h
// block: 2
// holds: worst >= ALIGN_OF(int) && worst >= ALIGN_OF(double)
// block: 8
// holds: ptr_is_aligned(aligned, 16) && (unsigned char*)aligned + 64 <= buf + sizeof(buf)
// block: 9
// in: static unsigned char buffer[8192]; void* some_pointer_into_a_buffer = buffer + 5000;
// holds: ptr_is_aligned(page_base, 4096) && ptr_span(p, page_base) < 4096
// block: 10
// in: void* memory = malloc(64); void* buf = ptr_align_up(memory, 16);
// then: free(memory);
#include <stdlib.h>
enum { ERROR_UNALIGNED_BUFFER = 1 };
// block: 11
// in: unsigned char buffer[64] = {0}; void* arena_cur = buffer; usize object_size = 8, arena_remaining = 64;
// holds: pad < 16 && needed == pad + 8 && ptr_is_aligned(buffer + pad, 16)
enum { OUT_OF_MEMORY = 1 };
// block: 12
// in: unsigned char buffer[128]; void* base = buffer; Header two[2]; void* header = two;
// holds: next == buffer + 64 && tail == (u8*)&two[1]
typedef struct { u32 kind; u32 size; } Header;
// block: 13
// in: Header two[2] = {{0, 0}, {0, 0}}; const void* packet = two;
// holds: payload == &two[1]
typedef struct { u32 kind; u32 size; } Header;
// block: 14
// in: Header two[2]; void* payload = &two[1];
// holds: header == &two[0]
typedef struct { u32 kind; u32 size; } Header;
// block: 15
// in: u8 buffer[10] = {0}; u8 *start = buffer, *cur = buffer + 4, *end = buffer + 10;
// holds: used == 4 && remaining == 6
// block: 16
// in: u8 buffer[10] = {0}; u8 *start = buffer, *cur = buffer + 4, *end = buffer + 10;
// holds: used == 4 && remaining == 6
// block: 17
// in: u8 buf[8] = {0}; usize buf_size = sizeof(buf); u8* user_ptr = buf + 3;
enum { ERROR_POINTER_OUT_OF_RANGE = 1 };
// block: 18
// in: u8 buf[8] = {0}; usize buf_size = sizeof(buf), user_len = 5; u8* user_ptr = buf + 3;
enum { ERROR_RANGE_OUT_OF_BOUNDS = 1 };
// block: 19
// in: MyStruct pool_buffer[4];
// holds: item == &pool_buffer[3]
typedef struct { int a; double b; } MyStruct;
// block: 20
// in: static Record data[11];
// holds: slot == &data[10]
typedef struct { int a; double b; } Record;
// block: 21
// in: int own = 1; void *user_supplied = NULL, *internal_default = &own;
// holds: buf == &own
// block: 22
// in: const char* config_name = NULL;
// holds: strcmp(name, "default") == 0
#include <string.h>
// block: 23
// in: int own = 1; void* ctx = &own;
// block: 24
// holds: off == offsetof(MyStruct, next)
#include <stddef.h>
typedef struct MyStruct { int value; struct MyStruct* next; } MyStruct;
// block: 25
// in: MyItem one = {5, {NULL}}; List list = {&one.node};
// holds: item == &one && item->x == 5
typedef struct Node { struct Node* next; } Node;
typedef struct { Node* first; } List;
static Node* list_pop(List* list) { Node* n = list->first; list->first = n->next; return n; }
// block: 26
// in: void* ptr = malloc(1);
// holds: tag == 0 && untagged == ptr && tagged == (uintptr_t)ptr
// then: free(ptr);
#include <stdlib.h>

// header: core/primitives/sizes.h
// block: 1
// holds: sizeof(AlignedCounter) == CANON_CACHE_LINE
// block: 2
// flags: -std=c11
// aligned_alloc came with C11
// holds: page != NULL
// then: free(page);
#include <stdlib.h>
// block: 3
// holds: MY_ALIGN >= CANON_DEFAULT_ALIGN && MY_ALIGN >= CANON_SIMD_ALIGN
// block: 4
// in: usize new_cap = 64;
typedef int Item;
enum { ERROR_CAPACITY_EXCEEDED = 1 };
// block: 5
// in: usize old_cap = 16;
// holds: new_cap == 24

// header: core/primitives/types.h
// block: 1
// in: struct { usize offset; } a = {64}, *arena = &a; usize size = 8;
enum { ERROR_OVERFLOW = 1 };

// header: core/region.h
// block: 1
// apart: each part is a way to use a region
// in: static u8 memory[1024]; Arena scratch; arena_init(&scratch, memory, sizeof(memory));
// in: Region r; region_begin(&r);
#include "core/scope.h"
typedef struct { int held; } Mutex;
static Mutex my_mutex;
static void mutex_unlock(Mutex* m) { m->held = 0; }
enum { OK, ERR_ONE, ERR_TWO, ERR_THREE };
static int step_one(Region* r) { (void)r; return OK; }
static int step_two(Region* r) { (void)r; return OK; }
static int step_three(Region* r) { (void)r; return OK; }

// header: core/scope.h
// block: 1
// in: arena_init(&scratch, memory, sizeof(memory));
// holds: arena_used(&scratch) == 0 && computed == 1
#include "core/arena.h"
static u8 memory[2048];
static Arena scratch;
static int computed;
static void compute_with(void* tmp) { computed += tmp != NULL; }
// block: 2
// in: const char* path = "/dev/null";
enum { ERR_OPEN = 1 };
static int read_and_process(FILE* f) { return fgetc(f) == EOF ? 0 : 1; }
// block: 3
#include <stdint.h>
#define log_info(format, value) (void)printf(format "\n", (unsigned long long)(value))
static uint64_t now_ns(void) { static uint64_t t; return ++t; }
static int setup_failed(void) { return 0; }
static void do_measured_work(void) { }
// block: 4
// flags: -pthread
// holds: pthread_mutex_trylock(&mtx) == 0
#include <pthread.h>
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static void critical_section(void) { }
static void update_shared_state(void) { }
// block: 5
// in: char tmp_path[] = "/tmp/canon-example-XXXXXX"; int fd = mkstemp(tmp_path);
// holds: fd == -1 && access(tmp_path, F_OK) != 0
#include <stdlib.h>
#include <unistd.h>
static void write_temp_file(int fd) { (void)fd; }
static void finalize(void) { }
// block: 6
// in: const char* path = "/dev/null";
#include <stdlib.h>
static void process(FILE* f, void* buf) { (void)f; (void)buf; }
// block: 7
// in: const char* path = "/dev/null";
static int error_condition(FILE* f) { (void)f; return 0; }
static void process(FILE* f) { (void)f; }
// block: 8
// flags: -pthread
// in: int condition = 0;
// in: retry: ;
#include <pthread.h>
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
// block: 9
// in: int key = 7, result = 1, fast_path = 0;
// holds: key == 0
static void scrub_key(int* key) { *key = 0; }
static void slow_path(int* key) { (void)key; }
// block: 10
// in: FILE* f = fopen("/dev/null", "r");
static void read_from(FILE* f) { (void)fgetc(f); }
static void process(void) { }

// header: core/slice.h
// block: 1
// holds: view.ptr == buf && view.len == 256
// block: 2
// with: 1
// holds: buf[5] == 0xFF
// block: 3
// with: 1
// holds: mid.ptr == buf + 4 && mid.len == 4 && tail.ptr == buf + 4 && tail.len == 252
// block: 4
// with: 1
// in: cbytes_t packet = bytes_as_const(view);
// holds: body.ptr == buf + 4 && body.len == 252
