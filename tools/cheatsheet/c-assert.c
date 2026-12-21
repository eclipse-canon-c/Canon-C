/* tools/cheatsheet/c-assert.c (VERIFY-318): CHEATSHEET.md's "assert",
 * each SAFE block in its unit: Config, the pool, the states and their
 * handlers are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Config { usize size; } Config;
void process(Config* cfg, usize n);
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Pool { usize capacity; } Pool;
usize do_work(Pool* pool);
void f(Pool* pool);
void f(Pool* pool) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum State { S_A, S_B, S_C };
int a(void);
int b(void);
int f(enum State state);
int f(enum State state) {
    /*@BODY@*/
    return 0;
}

// block: 4
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(bool config_unparseable);
void f(bool config_unparseable) {
    /*@BODY@*/
}
