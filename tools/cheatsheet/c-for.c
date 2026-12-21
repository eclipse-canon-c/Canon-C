/* tools/cheatsheet/c-for.c (VERIFY-319): CHEATSHEET.md's "for",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const u8* buf, usize len, u32 sum);
void f(const u8* buf, usize len, u32 sum) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(f64 x);
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 3
// split: usize idx = 0;
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(const i32* vals, usize n);
void f(const i32* vals, usize n) {
    /*@BODY@*/
}
