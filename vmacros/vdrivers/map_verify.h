/* map_verify.h -- algo/map/map.h under WP, by the -CC workflow's family
 * map: its 2 generic functions and the 2 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 * (compare.h), or, for a mapping, that write one element.
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "vmacros/vdrivers/algo_lemmas.h"

/* The typed mappings' callbacks: any that write one int, and nothing else. */
#define CANON_WP_MAP_TYPED_                map_any_int
#define CANON_WP_MAP_TYPED_IS_(f)          ((f) == &map_any_int)
#define CANON_WP_MAP_INPLACE_TYPED_        map_any_int_inplace
#define CANON_WP_MAP_INPLACE_TYPED_IS_(f)  ((f) == &map_any_int_inplace)
/*@ requires \valid(out) && \valid_read(in);
    assigns *out; */
extern void map_any_int(int* out, const int* in, void* ctx);
/*@ requires \valid(elem);
    assigns *elem; */
extern void map_any_int_inplace(int* elem, void* ctx);

#include "algo/map/map.h"
DEFINE_ALGO_MAP(int, int)
DEFINE_ALGO_MAP_INPLACE(int)
