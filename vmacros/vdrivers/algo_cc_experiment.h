/* algo_cc_experiment.h -- algo/ under WP (VERIFY-370). The contracts are the
 * headers' own; this file says what the callbacks are: any that write nothing
 * (compare.h), or, for map's, any that write one output element (map_impl.h).
 */
#define CANON_WP_ALGO

#include "core/primitives/compare.h"

/*@
    // a product grows with its factor
    lemma algo_grows: \forall integer a, b, c; a <= b && 0 <= c ==> a * c <= b * c;
    lemma algo_before: \forall integer a, b, c; 0 <= c && a * c < b * c ==> a < b;
    // the i-th of n slots of size bytes ends where a later one, or the end, begins
    lemma algo_slot: \forall integer i, n, size; 0 <= i < n && 0 < size ==>
      0 <= i * size && i * size + size <= n * size;
 */

#include "algo/any_all/any_all.h"
#include "algo/find/find.h"
#include "algo/search/search.h"
#include "algo/sort/sort.h"
#include "algo/reverse/reverse.h"
#include "algo/filter/filter.h"
#include "algo/unique/unique.h"
#include "algo/map/map.h"
