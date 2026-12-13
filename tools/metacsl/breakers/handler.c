/*
 * tools/metacsl/breakers/handler.c -- the contract handler's rule broken,
 * for MetAcsl and WP to refuse (VERIFY-250). Not part of the library: a
 * program tools/metacsl/metacsl.py runs as it runs a proof unit, with the
 * handler rules and the heap rules, and whose functions the pins name.
 *
 * core/primitives/contract.h: canon_contract_handler is "the library's
 * ONLY global mutable object", written "through contract_set_handler()
 * only". handler_written checks each write of every function but the
 * setter; handler_kept, that every function but the setter returns with
 * the handler it was called with.
 */
#include "core/primitives/contract.h"

/* Writes the handler itself, not through its setter: breaks
 * handler_written, at the write, and handler_kept, at the return. */
void breaker_writes_handler(contract_handler_fn handler) {
    canon_contract_handler = handler;
}

/* Sets the handler through its setter: keeps handler_written, which
 * checks the function's own writes, and breaks handler_kept, which asks
 * for the handler it was called with at the return. */
void breaker_sets_handler(contract_handler_fn handler) {
    contract_set_handler(handler);
}

/* Reads the handler: keeps both. */
int keeper_reads_handler(void) {
    return canon_contract_handler != NULL;
}
