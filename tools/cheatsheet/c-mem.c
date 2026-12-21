/* tools/cheatsheet/c-mem.c (VERIFY-318): CHEATSHEET.md's "memcpy /
 * memmove / memset / memcmp", each SAFE block in its unit: the buffers,
 * the sizes and the value are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(void* dest, const void* src, usize n);
void f(void* dest, const void* src, usize n) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8* buf, usize n, int value);
void f(u8* buf, usize n, int value) {
    u8 key[32] = { 0 };
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const void* a, const void* b, usize n);
void f(const void* a, const void* b, usize n) {
    /*@BODY@*/
}
