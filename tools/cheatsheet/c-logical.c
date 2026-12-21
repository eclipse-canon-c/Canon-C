/* tools/cheatsheet/c-logical.c (VERIFY-319): CHEATSHEET.md's "Logical",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool log_attempt(void);
void send(void);
void f(bool ready);
void f(bool ready) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Item { bool ok; } Item;
void use(const Item* item);
void f(const Item* p);
void f(const Item* p) {
    /*@BODY@*/
}
