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

// block: 3
// split: i32 temp[64];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(slice_i32 vals);
void f(slice_i32 vals) {
    /*@BODY@*/
}

// block: 4
// split: option_usize hit = algo_find_sorted_slice_i32(vals, &key, algo_cmp_i32, NULL);
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(usize x);
void f(slice_i32 vals, i32 key);
void f(slice_i32 vals, i32 key) {
    /*@BODY@*/
}
