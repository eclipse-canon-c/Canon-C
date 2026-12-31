/* util_lemmas_verify.h -- the lemmas that util/'s drivers give WP, proved
 * (VERIFY-390), by the -CC workflow's family util_lemmas, which asks for lemmas
 * alone (-wp-prop=@lemma), as algo_lemmas_verify.h does for algo/'s: WP proves
 * no lemma where it runs on functions named by -wp-fct, but uses each all the
 * same. Each util/ *_lemmas.h of this folder is included here, and the job fails
 * where one is not.
 */
#define CANON_WP_STEPS
#define _POSIX_C_SOURCE 200809L
#include "util/stopwatch.h"
#include "vmacros/vdrivers/stopwatch_lemmas.h"
#include "util/str/str_split.h"
#include "vmacros/vdrivers/str_split_lemmas.h"
#include "util/str/str_join.h"
#include "vmacros/vdrivers/str_join_lemmas.h"
#include "vmacros/vdrivers/cstr_join_lemmas.h"
#include "util/crc.h"
#include "util/str/intern.h"
#include "vmacros/vdrivers/intern_lemmas.h"

/* False on purpose, and pinned as unproved: with axioms that contradict one
 * another, or say too much, WP proves them, and the job fails. A text's CRC, its
 * hash and the length of a join depend on what is in memory, and two states need
 * not agree. */
/*@ check lemma util_control_crc{L1, L2}: \forall integer reg, poly, u8* data, integer n;
      0 <= n ==> crc_lsb32_run{L1}(reg, poly, data, n) == crc_lsb32_run{L2}(reg, poly, data, n);
    check lemma util_control_hash{L1, L2}: \forall char* s, integer n; 0 <= n ==> intern_fnv{L1}(s, n) == intern_fnv{L2}(s, n);
    check lemma util_control_joined{L1, L2}: \forall str_t* parts, integer n, sep;
      0 <= n ==> str_joined{L1}(parts, n, sep) == str_joined{L2}(parts, n, sep);
 */
