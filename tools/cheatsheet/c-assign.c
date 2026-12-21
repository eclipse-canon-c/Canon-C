/* tools/cheatsheet/c-assign.c (VERIFY-319): CHEATSHEET.md's "Assignment & compound assignment",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum { READY = 1 };
void f(int status);
void f(int status) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8 total, u8 sample);
void f(u8 total, u8 sample) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Buffer { u8* data; usize len; } Buffer;
void f(Buffer a);
void f(Buffer a) {
    /*@BODY@*/
}
