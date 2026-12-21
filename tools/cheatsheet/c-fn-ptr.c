/* tools/cheatsheet/c-fn-ptr.c (VERIFY-319): CHEATSHEET.md's "Function pointers",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef void (*EventHandler)(u32 event);
void f(EventHandler handler, u32 event);
void f(EventHandler handler, u32 event) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
