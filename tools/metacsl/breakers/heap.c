/*
 * tools/metacsl/breakers/heap.c -- the heap's rules broken, for MetAcsl
 * and WP to refuse (VERIFY-250). Not part of the library: a program
 * tools/metacsl/metacsl.py runs as it runs a proof unit, with the heap
 * rules and the handler rules, and whose functions the pins name.
 *
 * Only core/memory.h's mem_alloc and mem_free call malloc, calloc,
 * realloc or free (heap_raw); only mem_alloc_array_checked and vec's heap
 * constructor and destructor call mem_alloc, mem_free or
 * mem_alloc_array_checked (heap_wrappers). memory.h's own functions,
 * included here, keep both, as in the memory unit.
 */
#include "core/memory.h"

/* Calls malloc and free itself, not through mem_alloc and mem_free:
 * breaks heap_raw, at each call. */
void breaker_calls_malloc(void) {
    void* p = malloc(16u);
    free(p);
}

/* Calls mem_alloc and mem_free, not being documented to reach the heap:
 * breaks heap_wrappers, at each call. */
void breaker_calls_mem_alloc(void) {
    void* p = mem_alloc(16u);
    mem_free(p);
}
