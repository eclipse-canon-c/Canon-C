/* tools/cheatsheet/c-float.c (VERIFY-318): CHEATSHEET.md's
 * "Floating-point types", each SAFE block in its unit: x and reading are
 * the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(f64 x);
void f(f64 x) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(f64 x);
void f(f64 x) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(f64 reading);
void f(f64 reading) {
    /*@BODY@*/
}
