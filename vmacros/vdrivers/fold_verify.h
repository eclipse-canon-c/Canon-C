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

/* The folds' callbacks: any that write the accumulator, and nothing else. */
#define CANON_WP_FOLD_               fold_any_int
#define CANON_WP_FOLD_IS_(f)         ((f) == &fold_any_int)
#define CANON_WP_FOLD_RESULT_        fold_any_int_result
#define CANON_WP_FOLD_RESULT_IS_(f)  ((f) == &fold_any_int_result)

#include "algo/fold/fold.h"

/*@ requires \valid((char*)acc + (0 .. algo_fold_width - 1)) && \valid_read(elem);
    assigns ((char*)acc)[0 .. algo_fold_width - 1]; */
extern void fold_any_int(void* acc, const int* elem, void* ctx);
/*@ requires \valid((char*)acc + (0 .. algo_fold_width - 1)) && \valid_read(elem);
    assigns ((char*)acc)[0 .. algo_fold_width - 1]; */
extern result_bool_Error fold_any_int_result(void* acc, const int* elem, void* ctx);
DEFINE_ALGO_FOLD(int)
