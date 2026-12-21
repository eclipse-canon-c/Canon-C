/* tools/cheatsheet/c-subscript.c (VERIFY-318): CHEATSHEET.md's
 * "Subscript", each SAFE block in its unit: the buffer, its length, the
 * index and the error code are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8* buf, usize len, usize i);
void f(u8* buf, usize len, usize i) {
    /*@BODY@*/
}

// block: 2
// split: slice_i32 s = slice_i32_from(arr, len);
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
enum { ERROR_INDEX = 1 };
int f(i32* arr, usize len, usize i);
int f(i32* arr, usize len, usize i) {
    /*@BODY@*/
    return 0;
}
