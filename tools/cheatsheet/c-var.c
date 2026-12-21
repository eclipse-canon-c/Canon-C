/* tools/cheatsheet/c-var.c (VERIFY-318): CHEATSHEET.md's "Variable
 * definition", each SAFE block in its unit. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
usize f(void);
usize f(void) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(i32 v);
void f(i32 v) {
    /*@BODY@*/
}
