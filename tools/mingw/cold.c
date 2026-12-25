/* cold.c -- a longjmp out of a call in a function's cold part, to a setjmp in
 * the same function: what a contract's handler does that longjmps, where the
 * compiler puts the failing contract inline (VERIFY-361).
 *
 * At x86-64, Windows' longjmp unwinds the stack to the frame that setjmp was
 * given, in mingw-w64's setjmp.h __builtin_frame_address(0). GCC 16.2 at -O2
 * puts fail()'s call, with the abort() after it, into main.cold, and
 * describes the frame there at another address than main's. The unwinder
 * passes the frame it looks for and stops the program: STATUS_BAD_STACK,
 * 0xC0000028. Built with -fno-reorder-blocks-and-partition, main has no cold
 * part, and the program prints "back". cold.sh builds and runs both. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

static jmp_buf env;

static void handler(void) { longjmp(env, 1); }

static void (*volatile contract_handler)(void) = handler;

static inline void fail(void) { contract_handler(); abort(); }

int main(void) {
    if (setjmp(env) == 0) { fail(); }
    puts("back");
    return 0;
}
