/* algo_lemmas_verify.h -- the lemmas that algo/'s drivers give WP, proved
 * (VERIFY-388), by the -CC workflow's family lemmas, which asks for lemmas
 * alone (-wp-prop=@lemma).
 *
 * WP proves no lemma where it runs on functions named by -wp-fct, as the
 * families of algo/ do, but uses each all the same. So each *_lemmas.h of this
 * folder is included here, and the job fails where one is not.
 */
#define CANON_WP_ALGO
#define CANON_LEMMA_STEPS

/* The products first, where the provers have nothing else to look at, with five
 * lemmas of this file alone: the one step that they do not find among the rest,
 * in three, and what the bytes of a run of elements ask of it, in two. */
/*@ lemma algo_product_up: \forall integer i, j, size; i < j && 0 < size ==> (i + 1) * size <= j * size;
    lemma algo_product_as: \forall integer i, j, size; (i + 1) * size <= j * size ==> i * size + size <= j * size;
    lemma algo_product_next: \forall integer i, j, size; i < j && 0 < size ==> i * size + size <= j * size; */
#include "vmacros/vdrivers/algo_lemmas.h"
/*@ lemma algo_product_in: \forall integer lo, j, hi, size; lo <= j && j < hi && 0 < size ==>
      lo * size <= j * size && j * size + size <= hi * size;
    lemma algo_product_run: \forall integer lo, j, hi, size; lo <= j && j < hi && 0 < size ==>
      lo * size <= j * size && j * size + size <= lo * size + (hi - lo) * size && (j - lo) * size == j * size - lo * size; */

#include "core/primitives/compare.h"
#include "algo/sort/sort.h"
#include "vmacros/vdrivers/algo_place_lemmas.h"
#include "vmacros/vdrivers/algo_sorted_lemmas.h"
#include "vmacros/vdrivers/algo_kept_lemmas.h"
#include "vmacros/vdrivers/algo_reversed_lemmas.h"

#include "algo/map/map.h"
#include "vmacros/vdrivers/algo_mapped_lemmas.h"

/* False on purpose, and pinned as unproved: with axioms that contradict one
 * another, or say too much, WP proves them, and the job fails. Until compare.h
 * said that a callback reads its elements, the first was proved: each answer
 * the same whatever the elements held, so that every array was in order. */
/*@ check lemma algo_control_answers{L1, L2}: \forall algo_cmp_fn cmp, char* a, char* b, char* ctx;
      algo_order{L1}(cmp, a, b, ctx) == algo_order{L2}(cmp, a, b, ctx);
    check lemma algo_control_counts{L1, L2}: \forall char* base, integer n, size, algo_elem v;
      0 <= n && 0 < size ==> algo_count{L1}(base, 0, n, size, v) == algo_count{L2}(base, 0, n, size, v);
 */
