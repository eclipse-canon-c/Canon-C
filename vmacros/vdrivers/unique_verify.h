/* unique_verify.h -- algo/unique/unique.h under WP, by the -CC workflow's family
 * unique: its 1 generic function and the one its macro makes, at int
 * (VERIFY-374). The contracts are the header's own, those of the macro in its
 * body; this file says what the callbacks are: any that write nothing
 *(compare.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "core/slice.h"
DEFINE_SLICE(int)

#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_lemmas.h"

#include "algo/unique/unique.h"
DEFINE_ALGO_UNIQUE(int)
