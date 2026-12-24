/* tools/cheatsheet/c-define.c (VERIFY-319): CHEATSHEET.md's "#define macros",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u32 a, u32 b);
void f(u32 a, u32 b) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u32 lo, u32 hi);
void f(u32 lo, u32 hi) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 5
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
