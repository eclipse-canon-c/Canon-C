/* tools/cheatsheet/c-setjmp.c (VERIFY-318): CHEATSHEET.md's "setjmp /
 * longjmp", its SAFE block in its unit: the Result type, made once as the
 * program makes it, and risky_checked() are the program's. examples.py
 * says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
CANON_RESULT(int, Error)
result_int_Error risky_checked(void);
result_int_Error f(void);
result_int_Error f(void) {
    /*@BODY@*/
    return risky_checked();
}
