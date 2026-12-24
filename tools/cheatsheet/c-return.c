/* tools/cheatsheet/c-return.c (VERIFY-319): CHEATSHEET.md's "return",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/

// block: 3
// split: Diag diag = diag_init();
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Config { u16 port; } Config;
bool read_port(u32 raw, u16* port, Diag* diag);
bool load_config(u32 raw, Config* cfg, Diag* diag);
/*@FILE@*/
void f(u32 raw);
void f(u32 raw) {
    Config cfg = { 0 };
    /*@BODY@*/
}
