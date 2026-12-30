/* semantics.c -- the setups of semantics/'s examples: tools/header_examples/examples.py says how they are read. */

// header: semantics/diag.h
// block: 1
// in: const char* str = "1"; int val = 0;
// holds: val == 1
static bool parse_int(const char* s, int* out, Diag* diag) { (void)diag; *out = s[0] - '0'; return true; }
// block: 2
// in: Diag diag = diag_init();
// in: DIAG_PUSH(&diag, ERR_PARSE_FAILED, "invalid number format");
// holds: n > 0 && sent == n
static usize sent;
static void uart_write(const char* text, usize n) { (void)text; sent += n; }

// header: semantics/option/option.h
// block: 2
// flags: -std=gnu99 -Wno-return-type
// TRY_SOME is a statement expression, of GNU C; the block leaves out what the function returns with the value
// holds: result_int_error_unwrap_err(do_work()) == ERR_NOT_FOUND
#include "semantics/result/result.h"
#include "semantics/error.h"
typedef Error error;
CANON_OPTION(int)
CANON_RESULT(int, error)
static option_int get_optional_value(void) { return option_int_none(); }
// block: 3
// holds: x == 100
CANON_OPTION(int)
static option_int get_config(void) { return option_int_none(); }

// header: semantics/option/option_defn.h
// block: 1
// flags: -I semantics/option
// the block names the header alone
// holds: option_int_unwrap(x) == 42
// block: 2
// flags: -I semantics/option
// as above
// holds: option_int_unwrap(option_int_some(42)) == 42

// header: semantics/result/result_decl.h
// block: 1
// flags: -I semantics/result
// the block names the headers alone
// holds: result_int_error_unwrap(x) == 42

// header: semantics/result/result_defn.h
// block: 1
// flags: -I semantics/result
// as above
// holds: result_int_error_unwrap(result_int_error_ok(42)) == 42
// block: 2
// flags: -I semantics/result
// as above
// holds: result_int_error_unwrap(result_int_error_ok(42)) == 42
// block: 3
// flags: -I semantics/result
// as above
// holds: result_int_error_unwrap(result_int_error_ok(42)) == 42

// header: semantics/result/result.h
// block: 1
// in: example();
// holds: result_int_MyError_unwrap_err(parse(NULL)) == ERR_PARSE
#include <stdio.h>
// block: 2
// holds: result_int_error_unwrap_err(do_work()) == ERR_NOT_FOUND
#include "semantics/error.h"
typedef Error error;
CANON_RESULT(int, error)
static result_int_error step1(void) { return result_int_error_ok(1); }
static result_int_error step2(void) { return result_int_error_err(ERR_NOT_FOUND); }
// block: 3
// holds: result_int_error_unwrap_err(parse_file("none")) == ERR_IO_FAILED
#include "semantics/error.h"
typedef Error error;
CANON_RESULT(int, error)
static result_int_error read_file(const char* path) { (void)path; return result_int_error_err(ERR_NOT_FOUND); }
// block: 4
// holds: x == 123
#include "semantics/error.h"
typedef Error error;
CANON_RESULT(int, error)
static result_int_error parse_int(const char* s) { return result_int_error_ok((s[0] - '0') * 100 + 23); }
// block: 5
// flags: -std=gnu99
// TRY_UNWRAP is a statement expression, of GNU C
// holds: result_int_error_unwrap(do_work()) == 3
#include "semantics/error.h"
typedef Error error;
CANON_RESULT(int, error)
static result_int_error step1(void) { return result_int_error_ok(1); }
static result_int_error step2(void) { return result_int_error_ok(2); }
