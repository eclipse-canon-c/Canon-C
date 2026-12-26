/* any_all_verify.h -- algo/any_all/any_all.h under WP, by the -CC workflow's family
 * any_all: its 2 generic functions and the 2 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 *(compare.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "algo/any_all/any_all.h"
DEFINE_ALGO_ANY_ALL(int)
