/* tools/cheatsheet/c-qualifiers.c (VERIFY-318): CHEATSHEET.md's "const /
 * volatile qualifiers", each SAFE block in its unit. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
usize count_spaces(borrowed(const char*) s);
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool capitalize(const char* s, char* out, usize out_size);
/*@FILE@*/

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(void);
void f(void) {
    /*@BODY@*/
}
