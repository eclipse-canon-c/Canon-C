/*
 * VERIFY-393's probe: t3_assert.c
 *
 * the length as the function began, in an assertion
 *
 *     frama-c -eva tools/probes/verify-393/t3_assert.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
 */
static int count(const char *s)
{
    int n = 0;
    /*@ loop invariant 0 <= n <= 8;
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    /*@ assert n <= \at(strlen(s), Pre); */
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
