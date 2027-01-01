/* The typed priority queue, at int. The comparator is any that writes nothing
 * (compare.h), and the heap's order is claimed as the queue's own functions
 * claim it (VERIFY-427). */
#define CANON_WP_ALGO

#include "semantics/option/option_defn.h"
DEFINE_OPTION_STRUCT(int)
DEFINE_OPTION_FUNCTIONS(static inline, int)

#include "data/priority_queue.h"
DEFINE_PRIORITY_QUEUE(int)

/* Two take and give no element by name, and a comment in a macro's body
 * cannot name the type: that the queue holds ints is said here, on their
 * prototypes, which Frama-C merges with the macro's contracts. */
/*@ requires h->_pq.elem_size == sizeof(int); */
static inline option_int pq_int_pop_option(pq_int* h);

/*@ requires h->_pq.elem_size == sizeof(int); */
static inline option_int pq_int_peek_option(const pq_int* h);
