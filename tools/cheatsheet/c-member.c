/* tools/cheatsheet/c-member.c (VERIFY-319): CHEATSHEET.md's "Member access",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Sample { u32 value; } Sample;
DEFINE_DYNVEC(Sample)
void use(u32 value);
void f(Sample s);
void f(Sample s) {
    dynvec_Sample samples = dynvec_Sample_init();
    /*@BODY@*/
    dynvec_Sample_free(&samples);
}
