/* tools/cheatsheet/c-cast.c (VERIFY-319): CHEATSHEET.md's "Cast",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Person { u32 age; } Person;
int compare_ages(const Person* a, const Person* b);
int compare_ages_cmp(const void* a, const void* b, void* ctx);
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8* ptr);
void f(u8* ptr) {
    /*@BODY@*/
}
