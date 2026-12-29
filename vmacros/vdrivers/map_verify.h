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

/* The typed mappings' callbacks: any that write one int, and nothing else,
 * a function of the element and of ctx. */
/*@ axiomatic MapAnyInt {
      logic integer map_int_image(integer from, void* ctx);
      logic integer map_int_inplace_image(integer from, void* ctx);
    } */
#define CANON_WP_MAP_TYPED_MADE_(to, from, ctx)          ((to) == map_int_image(from, ctx))
#define CANON_WP_MAP_INPLACE_TYPED_MADE_(to, from, ctx)  ((to) == map_int_inplace_image(from, ctx))
#define CANON_WP_MAP_TYPED_                map_any_int
#define CANON_WP_MAP_TYPED_IS_(f)          ((f) == &map_any_int)
#define CANON_WP_MAP_INPLACE_TYPED_        map_any_int_inplace
#define CANON_WP_MAP_INPLACE_TYPED_IS_(f)  ((f) == &map_any_int_inplace)
/*@ requires \valid(out) && \valid_read(in);
    assigns *out;
    ensures *out == map_int_image(\old(*in), ctx); */
extern void map_any_int(int* out, const int* in, void* ctx);
/*@ requires \valid(elem);
    assigns *elem;
    ensures *elem == map_int_inplace_image(\old(*elem), ctx); */
extern void map_any_int_inplace(int* elem, void* ctx);

#include "algo/map/map.h"
#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_mapped_lemmas.h"
DEFINE_ALGO_MAP(int, int)
DEFINE_ALGO_MAP_INPLACE(int)
