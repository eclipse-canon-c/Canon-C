/* util.c -- the setups of util/'s examples: tools/header_examples/examples.py says how they are read. */

// header: util/parse.h
// block: 1
// holds: result_i64_Error_unwrap(r1) == 123 && result_i64_Error_unwrap(r2) == 456
// block: 2
// in: const char* str = "42 ";
// holds: result_i64_Error_unwrap(r) == 42 && *parse_skip_ws(end) == '\0'
// block: 3
// in: const char* text = "8080"; u16 port = 0;
// holds: port == 8080
