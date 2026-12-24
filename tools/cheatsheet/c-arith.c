/* tools/cheatsheet/c-arith.c (VERIFY-318): CHEATSHEET.md's "Arithmetic",
 * each SAFE block in its unit: the error codes and the operands are the
 * program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum { ERROR_OVERFLOW = 1 };
int f(usize count, usize elem_size, isize a, isize b);
int f(usize count, usize elem_size, isize a, isize b) {
    /*@BODY@*/
    return 0;
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum { ERROR_DIV_BY_ZERO = 1, ERROR_DIV_INVALID };
int f(usize total, usize count, isize num, isize den);
int f(usize total, usize count, isize num, isize den) {
    /*@BODY@*/
    return 0;
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(usize i, usize limit, usize x, usize lo, usize hi);
void f(usize i, usize limit, usize x, usize lo, usize hi) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8 hits, i16 sample, i16 a, i16 b, usize left, usize budget, usize used);
void f(u8 hits, i16 sample, i16 a, i16 b, usize left, usize budget, usize used) {
    /*@BODY@*/
}

// block: 5
// flags: -D_POSIX_C_SOURCE=200809L
// (stopwatch.h needs POSIX's clock_gettime, which -std=c99 leaves out)
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void work(void);
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 6
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u64 seed);
void f(u64 seed) {
    /*@BODY@*/
}
