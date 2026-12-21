/* tools/cheatsheet/c-fn-return.c (VERIFY-319): CHEATSHEET.md's "Return value",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(const char* s);
bool f(const char* input);
bool f(const char* input) {
    char name[16] = "";
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
