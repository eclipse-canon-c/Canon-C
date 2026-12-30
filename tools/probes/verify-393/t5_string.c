/*
 * VERIFY-393's probe: t5_string.c
 *
 * a loop invariant that asks whether it was a text then, with C's own predicate
 *
 *     frama-c -eva tools/probes/verify-393/t5_string.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
 */
static int count(const char *s)
{
    int n = 0;
    /*@ loop invariant 0 <= n <= 8 && \at(valid_read_string(s), Pre);
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
