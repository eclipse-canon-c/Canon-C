/* tools/cheatsheet/c-heap.c (VERIFY-318): CHEATSHEET.md's "malloc /
 * calloc / realloc / free", each SAFE block in its unit: Item, the count,
 * the arena and the error code are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Item { u32 id; } Item;
enum { ERROR_ALLOC = 1 };
int f(usize count);
int f(usize count) {
    /*@BODY@*/
    return 0;
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Item { u32 id; } Item;
enum { ERROR_ALLOC = 1 };
int f(Arena* a, usize count);
int f(Arena* a, usize count) {
    Arena scratch = *a;
    /*@BODY@*/
    return 0;
}

// block: 3
// split: dynvec_Item list = dynvec_Item_init();
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Item { u32 id; } Item;
/*@FILE@*/
void f(Item item);
void f(Item item) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Node { i32 value; } Node;
bool f(Arena* arena);
bool f(Arena* arena) {
    /*@BODY@*/
    return true;
}
