/* tools/cheatsheet/c-file.c (VERIFY-352): CHEATSHEET.md's "Files", each
 * SAFE block in its unit: the names it leaves to its program declared
 * here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use_message(const char* s);
bool f(const char* path, Arena* arena);
bool f(const char* path, Arena* arena) {
    /*@BODY@*/
    return text.len > 0u;
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool f(const char* path, const char* settings);
bool f(const char* path, const char* settings) {
    /*@BODY@*/
    return true;
}
