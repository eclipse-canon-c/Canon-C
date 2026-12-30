/*
 * VERIFY-393's probe: t7_library.c
 *
 * as util/str/str_join.h's cstr_join() had it: a predicate of two states, for each text
 *
 *     frama-c -eva tools/probes/verify-393/t7_library.c
 */
#include <string.h>

/*@ predicate kept{L1, L2}(char *s) =
        \forall integer k; 0 <= k <= \at(strlen(s), L1) ==> \at(s[k], L2) == \at(s[k], L1);
 */
/*@ requires \valid_read(t + (0 .. 1));
    requires \forall integer j; 0 <= j < 2 ==> valid_read_string(t[j]);
    assigns \nothing;
 */
static int texts(const char *const *t)
{
    int i;
    /*@ loop invariant 0 <= i <= 2;
        loop invariant \forall integer j; 0 <= j < 2 ==> kept{Pre, Here}((char *)t[j]);
        loop assigns i;
     */
    for (i = 0; i < 2; i++) {
        if (t[i][0] == '\0') { break; }
    }
    return i;
}

int main(void)
{
    const char *const two[2] = { "ab", "c" };
    return texts(two) == 2 ? 0 : 1;
}
