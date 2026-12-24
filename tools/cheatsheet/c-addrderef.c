/* tools/cheatsheet/c-addrderef.c (VERIFY-319): CHEATSHEET.md's "Address-of & dereference",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Counter { u32 count; } Counter;
void f(Counter* p);
void f(Counter* p) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void draw(str_t s);
void f(StringBuf* p);
void f(StringBuf* p) {
    StringBuf sb = *p;
    /*@BODY@*/
}
