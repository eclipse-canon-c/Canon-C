/* tools/cheatsheet/c-incdec.c (VERIFY-319): CHEATSHEET.md's "Increment / decrement",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8 retries, u32 events);
void f(u8 retries, u32 events) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8* buf, usize i);
void f(u8* buf, usize i) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(u8 b);
void f(const u8* buf, usize n);
void f(const u8* buf, usize n) {
    /*@BODY@*/
}
