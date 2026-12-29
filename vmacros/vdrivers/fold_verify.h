/* fold_verify.h -- algo/fold/fold.h under WP, by the -CC workflow's family
 * fold: the 2 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 * (compare.h), or, for a fold, that write the accumulator.
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "semantics/result/result.h"

/* The folds' callbacks: any that write the accumulator, an int here, and
 * nothing else, a function of what it held, of the element and of ctx. */
/*@ axiomatic FoldAnyInt {
      logic integer fold_int_step(integer acc, integer elem, void* ctx);
      predicate fold_int_goes_on(integer acc, integer elem, void* ctx);
    }
    // what the first n elements at p make of a, one step an element
    logic integer fold_int{L}(integer a, int* p, integer n, void* ctx) =
      n <= 0 ? a : fold_int_step(fold_int{L}(a, p, n - 1, ctx), p[n - 1], ctx);
 */
#define CANON_WP_FOLD_                fold_any_int
#define CANON_WP_FOLD_IS_(f)          ((f) == &fold_any_int)
#define CANON_WP_FOLD_RESULT_         fold_any_int_result
#define CANON_WP_FOLD_RESULT_IS_(f)   ((f) == &fold_any_int_result)
#define CANON_WP_FOLD_ACC_(acc)       *(int*)(acc)
#define CANON_WP_FOLD_AT_(acc)        (int*)(acc)
#define CANON_WP_FOLD_BY_(acc, ptr, n, ctx) \
  fold_int{Pre}(\at(*(int*)(acc), Pre), (int*)(ptr), n, ctx)
#define CANON_WP_FOLDED_(acc, ptr, n, ctx) \
  (*(int*)(acc) == CANON_WP_FOLD_BY_(acc, ptr, n, ctx))
#define CANON_WP_FOLD_WENT_ON_(acc, ptr, n, ctx) \
  (\forall integer j; 0 <= j < (n) ==> \
     fold_int_goes_on(CANON_WP_FOLD_BY_(acc, ptr, j, ctx), \at((ptr)[j], Pre), ctx))
#define CANON_WP_FOLD_STOPS_(acc, ptr, n, ctx) \
  (!fold_int_goes_on(CANON_WP_FOLD_BY_(acc, ptr, n, ctx), \at((ptr)[n], Pre), ctx))

#include "algo/fold/fold.h"

/*@ requires \valid((int*)acc) && \valid_read(elem);
    assigns *(int*)acc;
    ensures *(int*)acc == fold_int_step(\old(*(int*)acc), \old(*elem), ctx); */
extern void fold_any_int(void* acc, const int* elem, void* ctx);
/*@ requires \valid((int*)acc) && \valid_read(elem);
    assigns *(int*)acc;
    ensures *(int*)acc == fold_int_step(\old(*(int*)acc), \old(*elem), ctx);
    ensures \result.is_ok <==> fold_int_goes_on(\old(*(int*)acc), \old(*elem), ctx); */
extern result_bool_Error fold_any_int_result(void* acc, const int* elem, void* ctx);
DEFINE_ALGO_FOLD(int)
