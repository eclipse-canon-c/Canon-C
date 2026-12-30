/*
 * VERIFY-393's probe: t4_byte.c
 *
 * a loop invariant that asks for a character as the function began
 *
 *     frama-c -eva tools/probes/verify-393/t4_byte.c
 */
#include <string.h>

/*@ requires valid_read_string(s);
    assigns \nothing;
 */
static int count(const char *s)
{
    int n = 0;
    /*@ loop invariant 0 <= n <= 8 && s[0] == \at(s[0], Pre);
        loop assigns n;
     */
    while (s[n] != '\0') { n++; }
    return n;
}

int main(void)
{
    return count("ab") == 2 ? 0 : 1;
}
