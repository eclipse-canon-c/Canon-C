/* contract.c -- contract.h's three functions under CBMC, each against what
 * it does, for every handler and every argument (tools/cbmc/cbmc.py,
 * VERIFY-218).
 *
 * One harness a function, harness_<function>:
 *
 *   contract_default_handler  the hosted build's: it ends in abort() on
 *                             every path, a message or none, and never
 *                             returns. WP proves its contract on the loop
 *                             Frama-C's build puts in place of its stdio
 *                             body; CBMC checks the body that ships.
 *   contract_set_handler      the handler in place after it is the one
 *                             given; for NULL, the default handler in a
 *                             hosted build, and none, NULL, in a
 *                             freestanding one.
 *   contract_fail_            which every contract macro calls: the
 *                             handler in place, once, with the arguments
 *                             as given, then abort() in a hosted build; in
 *                             a freestanding one, the handler if one is in
 *                             place, then __builtin_trap(). It never
 *                             returns, a handler that returns included.
 *
 * Two paths: "hosted", and "freestanding" (CANON_FREESTANDING), which
 * leaves contract_default_handler out, as contract.h's #if does. cbmc.py
 * checks that path's preprocessed source has no contract_default_handler
 * and runs its harness on "hosted" alone (VERIFY-218). A freestanding
 * build under CANON_NO_GNU_EXTENSIONS stops in an endless loop, which no
 * bounded unwinding shows to end: not here.
 *
 * The C library's abort() and GCC's __builtin_trap() are defined here:
 * each checks that the handler was called as many times as the harness
 * expects, then ends the path, as CBMC's own abort() does. CBMC 5.95.1
 * lets a run go on past __builtin_trap(), a claim after it failing
 * (VERIFY-218 measured), where GCC's trap stops the program.
 * control_false_claim states something false of contract_set_handler, and
 * must fail.
 */
#define CANON_CONTRACT_IMPL
#include "core/primitives/contract.h"

#include <stddef.h>

_Bool nondet_bool(void);
int nondet_int(void);
contract_handler_fn nondet_handler(void);

/* The arguments of a contract's failure, and the handler's calls: those
 * made, and those the harness expects before the program stops. */
static const char *file_, *func_, *expr_, *msg_;
static int line_;
static int calls;
static int expected_calls;

/* Any line, any message or none, and each name one of two. */
static void any_failure(void)
{
    file_ = nondet_bool() ? "core/primitives/ptr.h" : "test.c";
    line_ = nondet_int();
    func_ = nondet_bool() ? "ptr_elem" : "main";
    expr_ = nondet_bool() ? "elem_size > 0" : "p != NULL";
    msg_ = nondet_bool() ? NULL : "a message";
}

/* A handler that checks what it is given and counts its calls; it returns,
 * as a handler must not, or it does not. */
static void recording(const char *file, int line, const char *func, const char *expr,
                      const char *msg)
{
    __CPROVER_assert(file == file_ && line == line_ && func == func_ && expr == expr_ && msg == msg_,
                     "the handler gets the arguments as given");
    calls++;
    if (nondet_bool()) {
        __CPROVER_assume(0);    /* a handler that does not return */
    }
}

void abort(void)
{
    __CPROVER_assert(calls == expected_calls, "abort() after the handler's calls, as many as expected");
    __CPROVER_assume(0);
}

void __builtin_trap(void)
{
    __CPROVER_assert(calls == expected_calls, "the trap after the handler's calls, as many as expected");
    __CPROVER_assume(0);
}

#ifndef CANON_FREESTANDING
void harness_contract_default_handler(void)
{
    any_failure();
    calls = 0;
    expected_calls = 0;
    contract_default_handler(file_, line_, func_, expr_, msg_);
    __CPROVER_assert(0, "contract_default_handler never returns");
}
#endif

void harness_contract_set_handler(void)
{
    const contract_handler_fn handler = nondet_handler();
    contract_set_handler(handler);
#ifdef CANON_FREESTANDING
    __CPROVER_assert(canon_contract_handler == handler, "the handler given, NULL as none");
#else
    __CPROVER_assert(canon_contract_handler == (handler != NULL ? handler : contract_default_handler),
                     "the handler given, or for NULL the default handler");
#endif
}

void harness_contract_fail_(void)
{
    /* recording, or NULL: the default handler in a hosted build, which
     * calls abort() itself, and none in a freestanding one. */
    const _Bool own = nondet_bool();
    any_failure();
    contract_set_handler(own ? recording : NULL);
    calls = 0;
    expected_calls = own ? 1 : 0;
    contract_fail_(file_, line_, func_, expr_, msg_);
    __CPROVER_assert(0, "contract_fail_ never returns");
}

void control_false_claim(void)
{
    contract_set_handler(recording);
    __CPROVER_assert(canon_contract_handler != recording, "false: the handler given is not in place");
}
