/* tools/cheatsheet/c-goto.c (VERIFY-318): CHEATSHEET.md's "goto /
 * labels", each SAFE block in its unit: the arena, compute_with(),
 * read_into() and use() are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void compute_with(void* p);
void f(Arena* a);
void f(Arena* a) {
    Arena scratch = *a;
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
int read_into(FILE* f, void* buf);
void use(void* buf);
int load(const char* path);
/*@FILE@*/
