/* tools/cheatsheet/c-array.c (VERIFY-318): CHEATSHEET.md's "Array", each
 * SAFE block in its unit. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 2
// split: array_i32_8 gains = array_i32_8_zero();
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool smooth(Arena* scratch, usize n);
/*@FILE@*/

// block: 4
// split: i32 storage[32];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(i32 x);
void f(i32 value);
void f(i32 value) {
    /*@BODY@*/
}

// block: 5
// split: u8 storage[64];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(u8 x);
void f(u8 byte);
void f(u8 byte) {
    /*@BODY@*/
}

// block: 6
// split: i32 storage[16];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(i32 x);
void f(i32 level);
void f(i32 level) {
    /*@BODY@*/
}

// block: 7
// split: u32 storage[32];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(u32 x);
void f(u32 deadline);
void f(u32 deadline) {
    /*@BODY@*/
}

// block: 8
// split: hashmap_slot slots[64];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void use(i32 x);
bool f(u64 id, i32 score);
bool f(u64 id, i32 score) {
    /*@BODY@*/
    return true;
}
