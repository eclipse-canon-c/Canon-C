/* tools/cheatsheet/c-restrict.c (VERIFY-318): CHEATSHEET.md's "restrict
 * qualifier", its SAFER block in its unit. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void copy(u8* dst, const u8* src, usize n);
/*@FILE@*/
