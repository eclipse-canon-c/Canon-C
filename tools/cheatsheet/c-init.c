/* tools/cheatsheet/c-init.c (VERIFY-318): CHEATSHEET.md's "Designated &
 * compound initializers", each SAFE block in its unit: UartConfig, as the
 * entry's RAW block defines it, and the buffer are the program's.
 * examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
typedef struct UartConfig { u32 baud; u8 data_bits; u8 stop_bits; bool parity; } UartConfig;
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(u8* buf, usize len);
void f(u8* buf, usize len) {
    /*@BODY@*/
}

// block: 3
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(void);
void f(void) {
    /*@BODY@*/
}
