/* algo.c -- the setups of algo/'s examples: tools/header_examples/examples.py says how they are read. */

// header: algo/any_all/any_all.h
// block: 2
// with: 1
// holds: found && !all_neg
// block: 3
// with: 1

// header: algo/any_all/any_all_mangle.h
// block: 1
// holds: !myns_any_int(slice_int_empty(), negative, NULL) && myns_all_int(slice_int_empty(), negative, NULL)
DEFINE_SLICE(int)
DEFINE_ALGO_ANY_ALL(int)
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }
// block: 2
// holds: !myns_any_int(slice_int_empty(), negative, NULL)
/*@FILE@*/
#include "algo/any_all/any_all.h"
DEFINE_SLICE(int)
DEFINE_ALGO_ANY_ALL(int)
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }
// block: 3
// holds: myns_all_int(slice_int_empty(), negative, NULL)
/*@FILE@*/
#include "algo/any_all/any_all.h"
DEFINE_SLICE(int)
DEFINE_ALGO_ANY_ALL(int)
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }

// header: algo/filter/filter.h
// block: 1
// holds: n == 3 && out[0] == 2 && out[1] == 4 && out[2] == 5
// block: 2
// with: 1
// holds: n == 3 && out[0] == 2 && out[1] == 4 && out[2] == 5
// block: 3
// with: 1
// holds: n == 3 && out[0] == 2 && out[1] == 4 && out[2] == 5
// block: 4
// with: 1
// holds: n == 3 && in[0] == 2 && in[1] == 4 && in[2] == 5
// block: 5
// holds: n == 3 && out[0] == 2 && out[1] == 4 && out[2] == 6 && m == 0

// header: algo/filter/filter_mangle.h
// block: 1
// holds: myns_filter_int(out, 1, slice_int_empty(), negative, NULL) == 0
DEFINE_SLICE(int)
DEFINE_ALGO_FILTER(int)
static int out[1];
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }
// block: 2
// holds: myns_filter_int(out, 1, slice_int_empty(), negative, NULL) == 0
/*@FILE@*/
#include "algo/filter/filter.h"
DEFINE_SLICE(int)
DEFINE_ALGO_FILTER(int)
static int out[1];
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }

// header: algo/find/find.h
// block: 1
// holds: found && idx == 2 && *(const int*)elem == -2
// block: 2
// with: 1
// holds: found && idx == 2 && *p == -2
// block: 3
// with: 1
// holds: option_int_unwrap(opt) == -2 && option_usize_unwrap(at) == 2
// block: 4
// holds: option_int_unwrap(opt) == -2 && option_usize_unwrap(at) == 2

// header: algo/find/find_mangle.h
// block: 1
// holds: option_int_is_none(myns_find_int(slice_int_empty(), negative, NULL))
// holds: option_usize_is_none(myns_find_index_int(slice_int_empty(), negative, NULL))
DEFINE_SLICE(int)
CANON_OPTION(int)
DEFINE_ALGO_FIND(int)
static bool negative(const void* e, void* ctx) { (void)ctx; return *(const int*)e < 0; }

// header: algo/fold/fold.h
// block: 1
// holds: total == 15
// block: 2
// holds: result_bool_Error_is_err(r) && sum == 3
// block: 3
// with: 1
// holds: wide == 15

// header: algo/fold/fold_mangle.h
// block: 1
// in: int sum = 0;
// in: myns_fold_int(&sum, slice_int_empty(), add, NULL);
// holds: result_bool_Error_is_ok(myns_fold_result_int(&sum, slice_int_empty(), add_result, NULL)) && sum == 0
DEFINE_SLICE(int)
DEFINE_ALGO_FOLD(int)
static void add(void* acc, const int* elem, void* ctx) { (void)ctx; *(int*)acc += *elem; }
static result_bool_Error add_result(void* acc, const int* elem, void* ctx) { add(acc, elem, ctx); return result_bool_Error_ok(true); }

// header: algo/map/map.h
// block: 1
// holds: output[0] == 0.5 && output[1] == 1.0 && output[2] == 1.5 && output[3] == 2.0
// holds: input[0] == 2 && input[1] == 3 && input[2] == 4 && input[3] == 5
// block: 2
// with: 1
// holds: output[0] == 1.0 && output[3] == 2.5 && input[0] == 3 && input[3] == 6
// block: 3
// holds: buf_out[0] == 0.5 && buf_out[1] == 1.0 && buf_out[2] == 1.5 && buf_out[3] == 2.0
// holds: buf_in[0] == 2 && buf_in[1] == 3 && buf_in[2] == 4 && buf_in[3] == 5

// header: algo/map/map_mangle.h
// block: 1
// in: myns_map_int_int(slice_int_empty(), slice_int_empty(), copy, NULL);
// in: myns_map_inplace_int(slice_int_empty(), next, NULL);
DEFINE_SLICE(int)
DEFINE_ALGO_MAP(int, int)
DEFINE_ALGO_MAP_INPLACE(int)
static void copy(int* out, const int* in, void* ctx) { (void)ctx; *out = *in; }
static void next(int* elem, void* ctx) { (void)ctx; (*elem)++; }
// block: 2
// in: myns_map_int_int(slice_int_empty(), slice_int_empty(), copy, NULL);
/*@FILE@*/
#include "algo/map/map.h"
DEFINE_SLICE(int)
DEFINE_ALGO_MAP(int, int)
static void copy(int* out, const int* in, void* ctx) { (void)ctx; *out = *in; }
// block: 3
// in: myns_map_inplace_int(slice_int_empty(), next, NULL);
/*@FILE@*/
#include "algo/map/map.h"
DEFINE_SLICE(int)
DEFINE_ALGO_MAP_INPLACE(int)
static void next(int* elem, void* ctx) { (void)ctx; (*elem)++; }

// header: algo/reverse/reverse.h
// block: 1
// holds: arr[0] == 5 && arr[1] == 4 && arr[2] == 3 && arr[3] == 2 && arr[4] == 1
// block: 2
// with: 1
// holds: arr[0] == 1 && arr[4] == 5 && is_pal
// block: 3
// with: 1
// holds: buf[0] == 1 && buf[1] == 2 && buf[2] == 3 && buf[3] == 4 && buf[4] == 5
// block: 4
// holds: buf[0] == 5 && buf[1] == 4 && buf[2] == 3 && buf[3] == 2 && buf[4] == 1

// header: algo/reverse/reverse_mangle.h
// block: 1
// in: myns_reverse_int(slice_int_empty());
// holds: myns_palindrome_int(slice_int_empty(), algo_cmp_i32, NULL)
DEFINE_SLICE(int)
DEFINE_ALGO_REVERSE(int)
// block: 2
// in: myns_reverse_int(slice_int_empty());
/*@FILE@*/
#include "algo/reverse/reverse.h"
DEFINE_SLICE(int)
DEFINE_ALGO_REVERSE(int)
// block: 3
// holds: myns_palindrome_int(slice_int_empty(), algo_cmp_i32, NULL)
/*@FILE@*/
#include "algo/reverse/reverse.h"
DEFINE_SLICE(int)
DEFINE_ALGO_REVERSE(int)

// header: algo/search/search.h
// block: 1
// holds: lo == 1 && hi == 4 && option_usize_unwrap(at) == 1 && found && range[0] == 1 && range[1] == 4
// block: 2
// with: 1
// holds: lo == 1 && hi == 4 && option_usize_unwrap(at) == 1 && found && range[0] == 1 && range[1] == 4
// block: 3
// holds: lo == 1 && hi == 4 && option_usize_unwrap(at) == 1 && found && range[0] == 1 && range[1] == 4

// header: algo/search/search_mangle.h
// block: 1
// in: int key = 1; usize range[2];
// in: slice_int none = slice_int_empty();
// in: myns_range_int(none, &key, algo_cmp_i32, NULL, range);
// holds: myns_lower_int(none, &key, algo_cmp_i32, NULL) == 0 && myns_upper_int(none, &key, algo_cmp_i32, NULL) == 0
// holds: option_usize_is_none(myns_find_int(none, &key, algo_cmp_i32, NULL)) && !myns_search_int(none, &key, algo_cmp_i32, NULL)
DEFINE_SLICE(int)
DEFINE_ALGO_SEARCH(int)

// header: algo/sort/sort.h
// block: 1
// holds: arr[0] == 11 && arr[1] == 12 && arr[2] == 22 && arr[3] == 25 && arr[4] == 34 && arr[5] == 64 && arr[6] == 90
// block: 2
// with: 1
// holds: ok && arr[0] == 11 && arr[6] == 90
// block: 3
// holds: buf[0] == 11 && buf[1] == 12 && buf[2] == 22 && buf[3] == 25 && buf[4] == 34 && buf[5] == 64 && buf[6] == 90

// header: algo/sort/sort_mangle.h
// block: 1
// in: myns_sort_int(slice_int_empty(), algo_cmp_i32, NULL, NULL, 0);
// holds: myns_is_sorted_int(slice_int_empty(), algo_cmp_i32, NULL)
DEFINE_SLICE(int)
DEFINE_ALGO_SORT(int)
// block: 2
// holds: ALGO_SORT_STACK_TEMP_MAX == 256
// block: 3
// holds: ALGO_SORT_STACK_TEMP_MAX == 256
// block: 4
// in: myns_sort_int(slice_int_empty(), algo_cmp_i32, NULL, NULL, 0);
/*@FILE@*/
#include "algo/sort/sort.h"
DEFINE_SLICE(int)
DEFINE_ALGO_SORT(int)
// block: 5
// holds: myns_is_sorted_int(slice_int_empty(), algo_cmp_i32, NULL)
/*@FILE@*/
#include "algo/sort/sort.h"
DEFINE_SLICE(int)
DEFINE_ALGO_SORT(int)

// header: algo/unique/unique.h
// block: 1
// holds: n == 3 && arr[0] == 1 && arr[1] == 2 && arr[2] == 3
// block: 2
// with: 1
// block: 3
// holds: n == 3 && buf[0] == 1 && buf[1] == 2 && buf[2] == 3
// block: 4
// holds: sv.len == 3 && buf[0] == 1 && buf[1] == 2 && buf[2] == 3 && n == 0

// header: algo/unique/unique_mangle.h
// block: 1
// holds: myns_unique_int(slice_int_empty(), algo_cmp_i32, NULL) == 0
DEFINE_SLICE(int)
DEFINE_ALGO_UNIQUE(int)
// block: 2
// holds: myns_unique_int(slice_int_empty(), algo_cmp_i32, NULL) == 0
/*@FILE@*/
#include "algo/unique/unique.h"
DEFINE_SLICE(int)
DEFINE_ALGO_UNIQUE(int)
