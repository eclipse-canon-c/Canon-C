/* tools/cheatsheet/c-if.c (VERIFY-319): CHEATSHEET.md's "if / else",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(usize len, usize max, bool truncated);
void f(usize len, usize max, bool truncated) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
#define MASK 0x04u
void f(u32 count, const void* ptr, u32 flags);
void f(u32 count, const void* ptr, u32 flags) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum Mode { MODE_A, MODE_B, MODE_C };
void run_a(void);
void run_b(void);
void f(enum Mode mode);
void f(enum Mode mode) {
    /*@BODY@*/
}
