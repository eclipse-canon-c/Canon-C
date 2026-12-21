/* tools/cheatsheet/c-while.c (VERIFY-319): CHEATSHEET.md's "while",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
bool device_ready(void);
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Jobs { u32 head; } Jobs;
bool next_job(Jobs* jobs, u32* job);
void handle(u32 job);
void f(Jobs jobs, u32 job);
void f(Jobs jobs, u32 job) {
    /*@BODY@*/
}
