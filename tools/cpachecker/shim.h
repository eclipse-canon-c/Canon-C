/* shim.h -- the idioms of tools/cbmc/'s harnesses in SV-COMP's, which
 * CPAchecker reads (tools/cpachecker/cpachecker.py, VERIFY-229).
 *
 * cpachecker.py preprocesses a unit of tools/cbmc/ with this file first
 * (gcc -E -P -std=c99 -include), so that CPAchecker checks the harnesses
 * CBMC checks, unchanged:
 *
 *   __CPROVER_assert(cond, desc)  a call of __assert_fail(desc, ...) where
 *                                 cond is false, as <assert.h>'s assert
 *                                 makes it: CPAchecker's default
 *                                 specification, "Assertion", is that no
 *                                 such call is reachable;
 *   __CPROVER_assume(cond)        a call of abort() where cond is false,
 *                                 as SV-COMP's assume_abort_if_not makes
 *                                 it: the paths where cond is false end
 *                                 there;
 *   nondet_u8, _u16, _u32, _u64   SV-COMP's __VERIFIER_nondet_uchar,
 *                                 _ushort, _uint and _ulong, at x86_64's
 *                                 LP64, which cpachecker.py gives
 *                                 CPAchecker (--64): uint8_t, uint16_t,
 *                                 uint32_t and uint64_t are glibc's
 *                                 unsigned char, unsigned short, unsigned
 *                                 int and unsigned long there;
 *   nondet_usize, _isize          __VERIFIER_nondet_ulong and _long:
 *                                 size_t and ptrdiff_t are unsigned long
 *                                 and long there (VERIFY-231).
 *
 * Those are the idioms bits.c and checked.c use; a unit that uses others
 * gets theirs when cpachecker.py takes it.
 */
#ifndef CANON_CPACHECKER_SHIM_H
#define CANON_CPACHECKER_SHIM_H

extern void __assert_fail(const char *assertion, const char *file, unsigned int line,
                          const char *function);
extern void abort(void);

#define __CPROVER_assert(cond, desc) \
    ((cond) ? (void)0 : __assert_fail((desc), __FILE__, __LINE__, __func__))
#define __CPROVER_assume(cond) ((cond) ? (void)0 : abort())

#define nondet_u8 __VERIFIER_nondet_uchar
#define nondet_u16 __VERIFIER_nondet_ushort
#define nondet_u32 __VERIFIER_nondet_uint
#define nondet_u64 __VERIFIER_nondet_ulong
#define nondet_usize __VERIFIER_nondet_ulong
#define nondet_isize __VERIFIER_nondet_long

#endif /* CANON_CPACHECKER_SHIM_H */
