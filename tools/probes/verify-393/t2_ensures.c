/*
 * VERIFY-393's probe: t2_ensures.c
 *
 * the length as the function began, in the contract only
 *
 *     frama-c -eva tools/probes/verify-393/t2_ensures.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
    ensures \result == \old(strlen(s));
 */
static int count(const char *s)
{
    int n = 0;
    /*@ loop invariant 0 <= n <= 8;
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
