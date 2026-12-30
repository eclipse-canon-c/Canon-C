/*
 * VERIFY-393's probe: t6_label.c
 *
 * the length at a label in the body
 *
 *     frama-c -eva tools/probes/verify-393/t6_label.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
 */
static int count(const char *s)
{
    int n = 0;
    /*@ ghost Start: ; */
    /*@ loop invariant 0 <= n <= 8;
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    /*@ assert n <= \at(strlen(s), Start); */
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
