/* reverse_verify.h -- algo/reverse/reverse.h under WP, by the -CC workflow's family
 * reverse: its 2 generic functions and the 2 its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 *(compare.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "vmacros/vdrivers/algo_place_lemmas.h"
#include "vmacros/vdrivers/algo_reversed_lemmas.h"
#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_lemmas.h"

#include "algo/reverse/reverse.h"
DEFINE_ALGO_REVERSE(int)
