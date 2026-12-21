/* tools/cheatsheet/c-sizeof.c (VERIFY-319): CHEATSHEET.md's "sizeof / _Alignof",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Item { u32 id; } Item;
void f(usize n);
void f(usize n) {
    /*@BODY@*/
}
