/* cstr_join_verify.h -- WP reads cstr_join() of util/str/str_join.h where it
 * stands, apart from str_join(): what its lemma brings with it, the C library's
 * strlen, costs the provers the other's.
 */
#define CANON_WP_STEPS
#include "util/str/str_join.h"
#include "vmacros/vdrivers/cstr_join_lemmas.h"
