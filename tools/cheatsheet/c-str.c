/* tools/cheatsheet/c-str.c (VERIFY-319): CHEATSHEET.md's "String functions",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* dir, const char* name);
void f(const char* dir, const char* name) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* user);
void f(const char* user) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* arg);
void f(const char* arg) {
    /*@BODY@*/
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* line);
void f(const char* line) {
    /*@BODY@*/
}

// block: 5
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(unsigned id, const char* name);
void f(unsigned id, const char* name) {
    /*@BODY@*/
}

// block: 6
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const char* const* parts, usize n);
void f(const char* const* parts, usize n) {
    /*@BODY@*/
}

// block: 7
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool f(Arena* arena, const char* a, const char* b);
bool f(Arena* arena, const char* a, const char* b) {
    /*@BODY@*/
    return same;
}
