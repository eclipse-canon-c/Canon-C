/*
 * tools/freestanding/handler.c: contract.h's freestanding stop, at run time
 * (VERIFY-177). A hosted program, so that it can print and exit, which
 * includes contract.h with CANON_FREESTANDING, as a freestanding build
 * does. freestanding.py builds it and runs it once for each case:
 *
 *   handler  a handler installed: called with the violation; it exits 0
 *   returns  a handler that returns: called, then the program stops
 *   null     a handler installed, then contract_set_handler(NULL): none
 *            is called, and the program stops
 *   none     no handler installed: the same
 *
 * The stop is __builtin_trap(), or under CANON_NO_GNU_EXTENSIONS an
 * endless loop. Nothing after the failed contract runs.
 */
#define CANON_FREESTANDING
#define CANON_CONTRACT_IMPL
#include "core/primitives/contract.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void printing_handler(const char* file, int line, const char* func,
                             const char* expr, const char* msg) {
    (void)printf("handler: %s:%d %s: %s: %s\n", file, line, func, expr,
                 msg != NULL ? msg : "(none)");
    (void)fflush(stdout);
}

static void exiting_handler(const char* file, int line, const char* func,
                            const char* expr, const char* msg) {
    printing_handler(file, line, func, expr, msg);
    exit(0);
}

static int checked(int x) {
    require_msg(x > 0, "x must be positive");
    return x;
}

int main(int argc, char** argv) {
    const char* c = argc > 1 ? argv[1] : "";
    volatile int zero = 0;   /* read at run time: no compiler folds the check */
    if (strcmp(c, "handler") == 0) {
        contract_set_handler(exiting_handler);
    } else if (strcmp(c, "returns") == 0) {
        contract_set_handler(printing_handler);
    } else if (strcmp(c, "null") == 0) {
        contract_set_handler(exiting_handler);
        contract_set_handler(NULL);
    } else if (strcmp(c, "none") != 0) {
        return 2;
    }
    (void)printf("before\n");
    (void)fflush(stdout);
    (void)checked(zero);
    (void)printf("after\n");
    return 3;
}
