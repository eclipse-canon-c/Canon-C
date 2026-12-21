/* tools/cheatsheet/c-strlit.c (VERIFY-318): CHEATSHEET.md's "String
 * literal / char[]", each SAFE block in its unit: input is the program's.
 * examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(void);
void f(void) {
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
void f(const char* input);
void f(const char* input) {
    /*@BODY@*/
}
