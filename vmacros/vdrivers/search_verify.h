/* search_verify.h -- algo/search/search.h under WP, by the -CC workflow's family
 * search: its 6 generic functions and the 5 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 *(compare.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "algo/search/search.h"
DEFINE_ALGO_SEARCH(int)
