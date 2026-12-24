/* tools/cheatsheet/c-bitwise.c (VERIFY-318): CHEATSHEET.md's "Bitwise",
 * each SAFE block in its unit: the operands are the program's.
 * examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u64 flags, u32 bit);
void f(u64 flags, u32 bit) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u64 x, u32 s);
void f(u64 x, u32 s) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u64 value);
void f(u64 value) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const u8* frame, usize len, const u8* data, usize n, const u8* more, usize m);
void f(const u8* frame, usize len, const u8* data, usize n, const u8* more, usize m) {
    /*@BODY@*/
}

// block: 5
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(usize x);
void f(usize i);
void f(usize i) {
    /*@BODY@*/
}
