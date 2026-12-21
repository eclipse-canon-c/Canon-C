/* tools/cheatsheet/c-do.c (VERIFY-319): CHEATSHEET.md's "do / while",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(u32 item);
void f(const u32* items, usize count);
void f(const u32* items, usize count) {
    /*@BODY@*/
}
