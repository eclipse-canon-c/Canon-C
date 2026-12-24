/* tools/cheatsheet/c-variadic.c (VERIFY-319): CHEATSHEET.md's "Variadic functions",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u64 count, usize total);
void f(u64 count, usize total) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* name, unsigned percent);
void f(const char* name, unsigned percent) {
    /*@BODY@*/
}
