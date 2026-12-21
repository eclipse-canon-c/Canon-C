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
