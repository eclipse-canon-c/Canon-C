/* tools/cheatsheet/c-switch.c (VERIFY-319): CHEATSHEET.md's "switch / case / default",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum Cmd { CMD_START, CMD_STOP, CMD_RESET };
void start(void);
void stop(void);
void f(enum Cmd cmd);
void f(enum Cmd cmd) {
    /*@BODY@*/
}
