/* shim.h -- the idioms of tools/cbmc/'s harnesses in SV-COMP's, which
 * CPAchecker reads (tools/cpachecker/cpachecker.py, VERIFY-229).
 *
 * cpachecker.py preprocesses a unit of tools/cbmc/ with this file first
 * (gcc -E -P -std=c99 -include; -std=c11 on lifetime.c's "c11" path), so
 * that CPAchecker checks the harnesses CBMC checks, unchanged:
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
 *                                 and long there (VERIFY-231);
 *   nondet_i8, _i16, _i32, _i64   __VERIFIER_nondet_char, _short, _int
 *                                 and _long: char is signed at x86_64,
 *                                 int64_t long (VERIFY-233);
 *   nondet_f32, _f64              __VERIFIER_nondet_float and _double;
 *   nondet_bool, nondet_int       __VERIFIER_nondet_bool and _int, ptr.c's
 *                                 and contract.c's (VERIFY-240);
 *   nondet_unsigned               __VERIFIER_nondet_uint, region.c's
 *                                 (VERIFY-242);
 *   __CPROVER_r_ok(p, n)          1, in an assumption only: arena.c's, that
 *                                 a buffer it allocated is readable, which
 *                                 an object malloc gives is (VERIFY-242);
 *   __CPROVER_isnanf, _isnand     glibc's __isnanf and __isnan, the
 *                                 tool's own test of NaN, as CBMC's are,
 *                                 not x != x, the test compare.h's
 *                                 comparators make (VERIFY-233).
 *
 * Those are the idioms bits.c, checked.c, compare.c, ptr.c, contract.c,
 * lifetime.c and the allocators' units use, but contract.c's
 * nondet_handler, which returns a handler and has no SV-COMP name: it
 * stays a function without a body; and CBMC's own pointer primitives,
 * __CPROVER_OBJECT_SIZE, __CPROVER_POINTER_OFFSET, __CPROVER_same_object,
 * __CPROVER_memory_leak and, vec.c's (VERIFY-434), __CPROVER_DYNAMIC_OBJECT,
 * which memory.c's claims and vec.c's use and SV-COMP has
 * no counterpart for: cpachecker.py does not run an entry that uses one,
 * and they are declared here, with their types at x86_64's LP64, only so
 * that CPAchecker reads a source that names them, which it refuses while
 * they are undeclared (VERIFY-242, VERIFY-243). A unit that uses others
 * gets theirs when cpachecker.py takes it.
 */
#ifndef CANON_CPACHECKER_SHIM_H
#define CANON_CPACHECKER_SHIM_H

extern void __assert_fail(const char *assertion, const char *file, unsigned int line,
                          const char *function);
extern void abort(void);
extern int __isnanf(float x);
extern int __isnan(double x);
extern unsigned long __CPROVER_OBJECT_SIZE(const void *p);
extern long __CPROVER_POINTER_OFFSET(const void *p);
extern _Bool __CPROVER_same_object(const void *p, const void *q);
extern _Bool __CPROVER_DYNAMIC_OBJECT(const void *p);
extern const void *__CPROVER_memory_leak;

#define __CPROVER_assert(cond, desc) \
    ((cond) ? (void)0 : __assert_fail((desc), __FILE__, __LINE__, __func__))
#define __CPROVER_assume(cond) ((cond) ? (void)0 : abort())

#define nondet_u8 __VERIFIER_nondet_uchar
#define nondet_u16 __VERIFIER_nondet_ushort
#define nondet_u32 __VERIFIER_nondet_uint
#define nondet_u64 __VERIFIER_nondet_ulong
#define nondet_usize __VERIFIER_nondet_ulong
#define nondet_isize __VERIFIER_nondet_long
#define nondet_i8 __VERIFIER_nondet_char
#define nondet_i16 __VERIFIER_nondet_short
#define nondet_i32 __VERIFIER_nondet_int
#define nondet_i64 __VERIFIER_nondet_long
#define nondet_f32 __VERIFIER_nondet_float
#define nondet_f64 __VERIFIER_nondet_double
#define nondet_bool __VERIFIER_nondet_bool
#define nondet_int __VERIFIER_nondet_int
#define nondet_unsigned __VERIFIER_nondet_uint
#define __CPROVER_r_ok(p, n) 1

#define __CPROVER_isnanf(x) __isnanf(x)
#define __CPROVER_isnand(x) __isnan(x)

#endif /* CANON_CPACHECKER_SHIM_H */
