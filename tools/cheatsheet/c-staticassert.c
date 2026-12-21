/* tools/cheatsheet/c-staticassert.c (VERIFY-318): CHEATSHEET.md's
 * "Compile-time assertion", its SAFE block in its unit, at file scope:
 * Header and BUFFER_SIZE are the program's. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct Header { u8 bytes[64]; } Header;
#define BUFFER_SIZE 4096
/*@FILE@*/
