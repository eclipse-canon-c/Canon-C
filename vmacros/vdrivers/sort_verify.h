/* sort_verify.h -- algo/sort/sort.h under WP, by the -CC workflow's family
 * sort: its 6 generic functions and the 2 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 *(compare.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "vmacros/vdrivers/algo_lemmas.h"

#include "algo/sort/sort.h"
#include "vmacros/vdrivers/algo_place_lemmas.h"
#include "vmacros/vdrivers/algo_sorted_lemmas.h"
#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_reversed_lemmas.h"
DEFINE_ALGO_SORT(int)
