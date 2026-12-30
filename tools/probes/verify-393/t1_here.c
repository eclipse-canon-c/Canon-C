/*
 * VERIFY-393's probe: t1_here.c
 *
 * the same of the length now
 *
 *     frama-c -eva tools/probes/verify-393/t1_here.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
 */
static int count(const char *s)
{
    int n = 0;
    /*@ loop invariant 0 <= n <= 8 && n <= strlen(s);
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
