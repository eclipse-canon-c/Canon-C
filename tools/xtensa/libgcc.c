/*
 * libgcc.c -- four of the routines Ubuntu's libgcc for xtensa-lx106 lacks
 * (tools/xtensa/xtensa.py, VERIFY-210): GCC's 64-bit multiply, divide
 * and remainder, which its libgcc2.c gives, through the routines that
 * libgcc does have, __udivmoddi4 and __divmoddi4, and __umulsidi3, which
 * xtensa.py builds from GCC's own lib1funcs.S with the other twenty.
 * The multiply takes its 64-bit product from 32-bit ones, so that it
 * calls no 64-bit multiply, itself.
 */
extern unsigned long long __umulsidi3(unsigned int a, unsigned int b);
extern unsigned long long __udivmoddi4(unsigned long long a, unsigned long long b,
                                       unsigned long long *r);
extern long long __divmoddi4(long long a, long long b, long long *r);

long long __muldi3(long long a, long long b);
long long __divdi3(long long a, long long b);
unsigned long long __udivdi3(unsigned long long a, unsigned long long b);
unsigned long long __umoddi3(unsigned long long a, unsigned long long b);

long long __muldi3(long long a, long long b)
{
    unsigned long long ua = (unsigned long long)a;
    unsigned long long ub = (unsigned long long)b;
    unsigned int al = (unsigned int)ua, ah = (unsigned int)(ua >> 32);
    unsigned int bl = (unsigned int)ub, bh = (unsigned int)(ub >> 32);

    return (long long)(__umulsidi3(al, bl) + ((unsigned long long)(al * bh + ah * bl) << 32));
}

/* libgcc2.c's __divmoddi4 stores the remainder through its pointer
 * whatever it is, where __udivmoddi4 takes a null one for none: given
 * null, it stored to address 0, and the tests' first signed 64-bit
 * division (saturating_test's, VERIFY-311) faulted there (VERIFY-312). */
long long __divdi3(long long a, long long b)
{
    long long r;

    return __divmoddi4(a, b, &r);
}

unsigned long long __udivdi3(unsigned long long a, unsigned long long b)
{
    return __udivmoddi4(a, b, 0);
}

unsigned long long __umoddi3(unsigned long long a, unsigned long long b)
{
    unsigned long long r;

    __udivmoddi4(a, b, &r);
    return r;
}
