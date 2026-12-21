/* tools/cheatsheet/c-widths.c (VERIFY-318): CHEATSHEET.md's "Integer types
 * & widths", each SAFE block in its unit: the operands are the program's.
 * examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const u8* buf, usize i);
void f(const u8* buf, usize i) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u16 w, u16 h);
void f(u16 w, u16 h) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(int n, usize len);
void f(int n, usize len) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u32 bit);
void f(u32 bit) {
    /*@BODY@*/
}
