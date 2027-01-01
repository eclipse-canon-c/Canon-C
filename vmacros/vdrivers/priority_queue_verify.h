/* priority_queue_verify.h -- data/priority_queue.h under WP: the unit
 * frama-c-priority-queue (VERIFY-022), for any comparator that writes nothing
 * since VERIFY-427. The contracts are the header's own; this file says what the
 * comparator is, compare.h's algo_any_cmp, and brings the lemmas.
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"
#include "vmacros/vdrivers/algo_lemmas.h"

#include "data/priority_queue.h"
#include "vmacros/vdrivers/algo_place_lemmas.h"
#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_reversed_lemmas.h"
#include "vmacros/vdrivers/algo_count_lemmas.h"
#include "vmacros/vdrivers/priority_queue_lemmas.h"
