/* tools/cheatsheet/c-ptr.c (VERIFY-318): CHEATSHEET.md's "Pointer
 * definition", each SAFE block in its unit: Config and use() are the
 * program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Config { int field; } Config;
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Config { int field; } Config;
void use(int value);
void f(Config* p);
/*@FILE@*/

// block: 3
// flags: -std=c11
// ALIGN_OF's C99 form defines a type inside offsetof, which Clang's
// -Wpedantic reports; compiled as C11, as the entry's note says.
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(int value);
void f(void* p);
/*@FILE@*/
