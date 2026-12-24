/* tools/cheatsheet/c-for.c (VERIFY-319): CHEATSHEET.md's "for",
 * each SAFE block in its unit: the names it leaves to its program
 * declared here. examples.py says how. */

// block: 1
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void f(const u8* buf, usize len, u32 sum);
void f(const u8* buf, usize len, u32 sum) {
    /*@BODY@*/
}

// block: 2
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(f64 x);
void f(void);
void f(void) {
    /*@BODY@*/
}

// block: 3
// split: usize idx = 0;
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(const i32* vals, usize n);
void f(const i32* vals, usize n) {
    /*@BODY@*/
}

// block: 4
// split: algo_map_slice_u16_f32(volts, raw, to_volts, NULL);
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(slice_f32 volts, slice_u16 raw);
void f(slice_f32 volts, slice_u16 raw) {
    /*@BODY@*/
}

// block: 5
// split: i32 high[64];
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(slice_i32 vals, i32 limit);
void f(slice_i32 vals, i32 limit) {
    /*@BODY@*/
}

// block: 6
// split: i64 total = 0;
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(slice_i32 vals);
void f(slice_i32 vals) {
    /*@BODY@*/
}

// block: 7
// split: usize left = algo_unique_slice_i32(vals, algo_cmp_i32, NULL);
/*@INCLUDES@*/
/*@DIRECTIVES@*/
/*@FILE@*/
void f(slice_i32 vals);
void f(slice_i32 vals) {
    /*@BODY@*/
}

// block: 8
/*@INCLUDES@*/
/*@DIRECTIVES@*/
void use(u8 x);
void f(void);
void f(void) {
    /*@BODY@*/
}
