/* tools/cheatsheet/c-breakcont.c (VERIFY-319): CHEATSHEET.md's "break / continue",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool skip(usize i);
void use(usize i);
void f(usize n);
void f(usize n) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
enum Cmd { CMD_STOP, CMD_RUN };
void run(enum Cmd cmd);
void f(const enum Cmd* cmds, usize n);
void f(const enum Cmd* cmds, usize n) {
    /*@BODY@*/
}
