#!/usr/bin/env python3
"""
cbmc.py -- the headers' functions under CBMC, the bounded model checker,
each against what it computes, for every input (VERIFY-214 to VERIFY-222,
VERIFY-227, VERIFY-228), and those of data/ and semantics/ whose goals WP
leaves unproved: the vector's, Option's, Result's, the bitset's, the
hashmap's, array.h's, borrow.h's, vec_fmt.h's and the priority queue's
(VERIFY-259 to VERIFY-262); and the three containers that grow in the heap
(VERIFY-387) and util/ (VERIFY-389), which no proof reads; and what a hash map
is for, on small ones (VERIFY-412), and what a priority queue is (VERIFY-416).

Frama-C's WP proves the contracts, and CBMC checks the same functions by
another method: it turns a claim about C code into a SAT problem, bit for
bit, over every value of its inputs, and decides it. Each unit below is a
file of harnesses, harness_<function>, one for each function of its
header: the function's arguments nondeterministic, its contract's
`requires` assumed, and what it computes asserted from a statement written
there, not from its `ensures` nor its code (each file says how):

    tools/cbmc/bits.c      core/primitives/bits.h's eighteen functions
                           (VERIFY-214)
    tools/cbmc/checked.c   core/primitives/checked.h's thirty-five (VERIFY-215,
                           the five at i64 VERIFY-399)
    tools/cbmc/saturating.c
                           core/primitives/saturating.h's thirty
                           (VERIFY-311)
    tools/cbmc/compare.c   core/primitives/compare.h's twenty-four
                           comparators (VERIFY-216)
    tools/cbmc/ptr.c       core/primitives/ptr.h's twenty-one functions,
                           its pointers into an object of any size
                           below 2^56 bytes, CBMC's offsets (VERIFY-217)
    tools/cbmc/contract.c  core/primitives/contract.h's three functions,
                           the handler's and its failure's (VERIFY-218)
    tools/cbmc/lifetime.c  core/primitives/lifetime.h's lifetime ids, for
                           every value of the counter (VERIFY-218)
    tools/cbmc/memory.c    core/memory.h's twenty-seven functions, on
                           ranges in objects of 16 bytes (VERIFY-219)
    tools/cbmc/arena.c     core/arena.h's twenty-three functions, for any
                           arena its invariant allows (VERIFY-220)
    tools/cbmc/pool.c      core/pool.h's twenty-one functions, for any
                           pool of up to 32 slots of up to 512 bytes
                           (VERIFY-221)
    tools/cbmc/region.c    core/region.h's twelve functions, for any
                           Region its invariant allows (VERIFY-222)
    tools/cbmc/slice.c     core/slice.h's forty-one functions, its
                           twenty-seven and DEFINE_SLICE's fourteen, on
                           views of up to 16 bytes (VERIFY-227)
    tools/cbmc/ownership.c core/ownership.h's eight functions,
                           DEFINE_OWNED's five and DEFINE_BORROWED's
                           three (VERIFY-228)
    tools/cbmc/vec.c       data/vec/vec.h's six functions at int whose
                           goals frama-c-vec leaves unproved, not its
                           every function ('87, VERIFY-259)
    tools/cbmc/option.c    semantics/option/option.h's six combinators at
                           int whose goals frama-c-option leaves
                           unproved, each a call through a callback
                           (VERIFY-260)
    tools/cbmc/result.c    semantics/result/result.h's five combinators
                           at (int, VErr) whose goals frama-c-result
                           leaves unproved, each a call through a
                           callback (VERIFY-260)
    tools/cbmc/bitset.c    data/bitset.h's ten functions whose goals
                           frama-c-bitset leaves unproved (VERIFY-261;
                           twelve until VERIFY-444), and eight whose
                           answer no contract states (VERIFY-431)
    tools/cbmc/hashmap.c   the hashmap's mask, hm_home (VERIFY-262)
    tools/cbmc/hashmap_typed.c
                           every function of data/hashmap/'s three headers,
                           sixteen, at u64 -> int, on any map of up to four
                           slots that is sound (VERIFY-412)
    tools/cbmc/pq_order.c  priority_queue.h's nine functions that keep its
                           order or give its front element, for any
                           comparator, on up to seven elements (VERIFY-416)
    tools/cbmc/array.c     data/array.h's three at (int, 8) (VERIFY-262),
                           and its length and its size (VERIFY-431)
    tools/cbmc/borrow.c    semantics/borrow.h's two equalities (VERIFY-262),
                           and a borrowed string's cut (VERIFY-431)
    tools/cbmc/vec_fmt.c   data/vec/vec_fmt.h's callback formatter at int
                           (VERIFY-262)
    tools/cbmc/priority_queue.c
                           data/priority_queue.h's pq_cmp_ (VERIFY-262)
    tools/cbmc/dynvec.c    data/convenience/dynvec.h's twenty-four
                           functions at int (VERIFY-387)
    tools/cbmc/smallvec.c  data/convenience/smallvec.h's twenty-four at
                           (int, 2) (VERIFY-387)
    tools/cbmc/dynstring.c data/convenience/dynstring.h's twenty-three
                           (VERIFY-387)
    tools/cbmc/crc.c, file.c, intern.c, log.c, parse.c, random.c,
    stopwatch.c, str.c, str_join.c, str_split.c, str_view.c
                           util/'s eleven headers that have functions, all
                           ninety-eight (VERIFY-389, VERIFY-406)

Each harness of bits.c and checked.c runs on two paths, the header as GCC
compiles it, its builtins, which CBMC models, and with the header's
FORCE_FALLBACK macro, the portable code WP proves; compare.h, ptr.h and
saturating.h have no builtin, and one path, "portable". contract.c runs on
two, "hosted" and "freestanding" (CANON_FREESTANDING); lifetime.c on the
three levels of lifetime.h's atomic ladder a GCC build reaches, "c11",
"gnu" and "plain"; memory.c on one, "hosted", a freestanding build leaving
the heap's three out and changing no other function; arena.c and pool.c on
two, "release" and "debug" (CANON_ARENA_DEBUG, CANON_LIFETIME_DEBUG);
region.c on five,
"default", "ndebug" (NDEBUG), "strict" (NDEBUG, CANON_STRICT), "no_parent"
(CANON_NO_REGION_PARENT, which leaves region_set_parent out) and "debug";
slice.c on three, "default", "ndebug" (NDEBUG) and "odd" (DEFINE_SLICE's
element a struct of three bytes, where the others have i32); ownership.c
on two, "default" and "no_require" (CANON_NO_REQUIRE, which turns
require_msg, ownership.h's only check, off); vec.c on the same two, its
'functions' those it names, its 'goals' the proof job whose unproved
goals name them and the prefix of its instance's functions, its 'mangle'
the header's file of names and the instance's parameters; option.c and
result.c on one, "default", their combinators making no check that
CANON_NO_REQUIRE or NDEBUG turns off; bitset.c on vec.c's two, its names
the header's own functions, it having no file of names (VERIFY-261);
array.c on the same two, its names its header's at its 'instance';
hashmap.c, borrow.c, vec_fmt.c and priority_queue.c on one (VERIFY-262);
vec_slice.c and pq_typed.c on one, their names their header's at their
'instance' (VERIFY-369); algo.c on one, for the functions of algo/'s eight
*_impl.h files (VERIFY-370).
algo_typed.c on one, for the nineteen algo/'s macros make (VERIFY-374).
hashmap_typed.c on one, for the sixteen of data/hashmap/ (VERIFY-412);
pq_order.c on one, for nine of priority_queue.h (VERIFY-416).
dynvec.c, smallvec.c and dynstring.c on three, "default", "no_require" and
"debug" (CANON_LIFETIME_DEBUG, a lifetime in each vector and string), malloc
and realloc failing as they may (VERIFY-387).
util/'s eleven on two, "default" and "no_require"; what they call of the C
library or of the system, a stream, a number read from a text, the clock, is
the unit's own, and may answer as the standard lets it (VERIFY-389).
Each with CBMC's checks of undefined
behaviour beside the harness's own claims: FLAGS, and a unit's own, ptr.c's
of pointer arithmetic, lifetime.c's --nondet-static, its counter any
value, and memory.c's and vec.c's --malloc-may-fail --malloc-fail-null,
malloc failing as it may. Not --conversion-check, which also
reports a conversion to an unsigned type, which C defines (modulo), and so
reports bits_bswap16's fallback, whose cast to u16 of an int above 65535
its contract states; nor --unsigned-overflow-check, unsigned arithmetic
wrapping by C's rule. CBMC solves with MiniSat, its own; a run SOLVERS
names solves with Z3, Ubuntu's z3 package, which decides in seconds the
wider multiplications MiniSat does not in ten minutes (VERIFY-215, the
author's choice), ptr_elem's index times its element size, which MiniSat
does not in three (VERIFY-217), and mem_alloc_array_checked's size times
count, nor in five (VERIFY-219). A run UNDECIDED names is not
run: no solver tried decides it within minutes, and its record, which
must name the harness, says which were tried and for how long; WP and the
tests hold it.

A property SET_ASIDE names is CBMC's false report, set aside strictly
(VERIFY-217, the author's choice): its harness is verified when exactly
those properties fail and every other holds, and one of them holding is a
problem, the entry stale. CBMC 5.95.1 reports every negative pointer
difference as a signed overflow: its test of an overflow of p - q is
exactly p < q, while the difference it computes is right, and ptr_diff
returns negative differences by its contract. CBMC decides each property
apart, a failed one not assumed after it, so the harness's own claim still
holds for every pair of pointers. The record must name the property.

A function ABSENT names is one a path leaves out, as its header's #if
does (VERIFY-218): contract_default_handler in a freestanding build,
lifetime.h's canon_lifetime_inc64_cas_, MSVC's at x86, on every path, the
author's choice, and arena_stats in a release build (VERIFY-220). "run"
checks that path's source, as CBMC preprocesses
it, has no such name, and does not run the function's harness there; a
function every path of its unit leaves out has none. The record must name
the function.

A harness passes when CBMC says "VERIFICATION SUCCESSFUL", within TIMEOUT
seconds (by MiniSat, at the second of two tries at the latest: FIRST, below).
Each unit's control_false_claim, a false claim, must fail on
each path, with its one property: a run where CBMC finds nothing wrong
there means nothing. Every function of a header must have its harness,
and every harness a function: a macro's, DEFINE_SLICE's, DEFINE_OWNED's
and DEFINE_BORROWED's, at the instance its unit names (VERIFY-227,
VERIFY-228). A unit with 'functions' has a harness for each it names and
none other; "check" holds the names to the goals its proof job pins, read
as 8 · Records reads them (VERIFY-259): each pinned goal of the instance
is the goal of the function whose name is the longest of the instance's
to begin it, the names read from the header's file of names (VERIFY-260),
or from the header's own functions where it has none (VERIFY-261), and
that function must be a named one; and each named function must have a
pinned goal. A name that ends in _ begins its goals without another, as
WP writes pq_cmp_'s (VERIFY-262).

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/checked.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/saturating.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/compare.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ptr.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/contract.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/lifetime.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/memory.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/arena.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/pool.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/region.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/slice.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ownership.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/vec.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/option.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/result.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/bitset.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/hashmap.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/array.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/borrow.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/vec_fmt.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/priority_queue.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/dynvec.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/smallvec.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/dynstring.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/str.c     (and util/'s others)
    python3 tools/cbmc/cbmc.py check

"run" writes each harness's output to cbmc_out/, run from the repository's
root, and fails on a harness not verified, a control not refuted, a
function without its harness, or a function a path should leave out
there. "check" is 8 · Records': each header's functions and its unit's
harnesses, one for one, but those no path defines, or a unit's named
functions and the goals its proof job pins; each UNDECIDED, SOLVERS
and SET_ASIDE entry naming a harness of its unit and a path, and each
ABSENT entry a function of its header and a path; each UNDECIDED run's
record naming its harness, each SET_ASIDE property's record naming the
property, and each ABSENT function's record naming the function.
"""
import os
import re
import shutil
import signal
import subprocess
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = 'cbmc_out'
TIMEOUT = 600         # seconds a harness
# MiniSat is quick or slow on a formula by the order of its parts: a change in a
# header that a harness does not speak of took one from 75 s to over 600. What
# it has not decided in FIRST seconds it is given again in another form, the
# parts that no claim depends on left out, or not, for TIMEOUT (VERIFY-436).
FIRST = 300
SLICE = '--slice-formula'
CBMC = 'cbmc'
# compare.h includes "core/primitives/types.h", from the repository's root.
INCLUDES = ['-I', os.path.join(ROOT, 'core', 'primitives'), '-I', os.path.join(ROOT, 'core'),
            '-I', ROOT]
# As built, and without the checks of its contracts (VERIFY-389).
BOTH = {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']}
# The paths of the three containers that grow in the heap (VERIFY-387).
GROWING = {'default': [], 'no_require': ['-DCANON_NO_REQUIRE'], 'debug': ['-DCANON_LIFETIME_DEBUG']}
# Each unit: the header whose functions it holds, its paths, and its own
# checks beside FLAGS.
UNITS = {
    'tools/cbmc/bits.c': {
        'header': 'core/primitives/bits.h',
        'paths': {'builtins': [], 'fallback': ['-DCANON_BITS_FORCE_FALLBACK']},
    },
    'tools/cbmc/checked.c': {
        'header': 'core/primitives/checked.h',
        'paths': {'builtins': [], 'fallback': ['-DCANON_CHECKED_FORCE_FALLBACK']},
    },
    'tools/cbmc/saturating.c': {
        'header': 'core/primitives/saturating.h',
        'paths': {'portable': []},
    },
    'tools/cbmc/compare.c': {
        'header': 'core/primitives/compare.h',
        'paths': {'portable': []},
    },
    'tools/cbmc/ptr.c': {
        'header': 'core/primitives/ptr.h',
        'paths': {'portable': []},
        'flags': ['--pointer-overflow-check', '--pointer-primitive-check'],
    },
    'tools/cbmc/contract.c': {
        'header': 'core/primitives/contract.h',
        'paths': {'hosted': [], 'freestanding': ['-DCANON_FREESTANDING']},
    },
    'tools/cbmc/lifetime.c': {
        'header': 'core/primitives/lifetime.h',
        'paths': {'c11': ['-DCANON_LIFETIME_DEBUG'],
                  'gnu': ['-DCANON_LIFETIME_DEBUG', '--c99'],
                  'plain': ['-DCANON_LIFETIME_DEBUG', '-DCANON_LIFETIME_NO_ATOMICS']},
        'flags': ['--nondet-static'],
    },
    'tools/cbmc/memory.c': {
        'header': 'core/memory.h',
        'paths': {'hosted': []},
        'flags': ['--malloc-may-fail', '--malloc-fail-null'],
    },
    'tools/cbmc/arena.c': {
        'header': 'core/arena.h',
        'paths': {'release': [], 'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG']},
    },
    'tools/cbmc/pool.c': {
        'header': 'core/pool.h',
        'paths': {'release': [], 'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG']},
    },
    'tools/cbmc/region.c': {
        'header': 'core/region.h',
        'paths': {'default': [], 'ndebug': ['-DNDEBUG'], 'strict': ['-DNDEBUG', '-DCANON_STRICT'],
                  'no_parent': ['-DCANON_NO_REGION_PARENT'],
                  'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG']},
    },
    'tools/cbmc/slice.c': {
        'header': 'core/slice.h',
        'instance': {'type': 'elem'},
        'paths': {'default': [], 'ndebug': ['-DNDEBUG'], 'odd': ['-DSLICE_ELEM_ODD']},
    },
    'tools/cbmc/ownership.c': {
        'header': 'core/ownership.h',
        'instance': {'type': 'elem'},
        'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']},
    },
    # '87: not every function of the header, but those whose goals a proof
    # job leaves unproved, at its instance (VERIFY-259). 'goals' names the
    # job and the prefix of its instance's functions; check holds the list
    # to the goals the job pins.
    'tools/cbmc/vec.c': {
        'header': 'data/vec/vec.h',
        'functions': ['vec_int_fill', 'vec_int_insert', 'vec_int_remove',
                      'vec_int_append_array', 'vec_int_alloc', 'vec_int_free'],
        'goals': ('frama-c-vec', 'vec_int_'),
        'mangle': ('data/vec/vec_mangle.h', {'type': 'int'}),
        'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']},
        'flags': ['--malloc-may-fail', '--malloc-fail-null'],
    },
    # '87's second part: the combinators, each goal the run-time check at a
    # call through the caller's pointer, \valid_function (VERIFY-260).
    'tools/cbmc/option.c': {
        'header': 'semantics/option/option.h',
        'functions': ['option_int_map', 'option_int_and_then', 'option_int_or_else',
                      'option_int_filter', 'option_int_combine_with', 'option_int_eq'],
        'goals': ('frama-c-option', 'option_int_'),
        'mangle': ('semantics/option/option_mangle.h', {'T': 'int'}),
        'paths': {'default': []},
    },
    'tools/cbmc/result.c': {
        'header': 'semantics/result/result.h',
        'functions': ['result_int_VErr_map', 'result_int_VErr_map_err',
                      'result_int_VErr_and_then', 'result_int_VErr_or_else',
                      'result_int_VErr_eq'],
        'goals': ('frama-c-result', 'result_int_VErr_'),
        'mangle': ('semantics/result/result_mangle.h', {'t': 'int', 'e': 'VErr'}),
        'paths': {'default': []},
    },
    # '87's third part: the bitset, the author's choice (VERIFY-261). Its
    # names are its header's own functions: it has no file of names.
    'tools/cbmc/bitset.c': {
        'header': 'data/bitset.h',
        'functions': ['bitset_init', 'bitset_clear_padding', 'bitset_set', 'bitset_clear',
                      'bitset_toggle', 'bitset_clear_all', 'bitset_set_all',
                      'bitset_as_bytes', 'bitset_as_cbytes', 'bitset_as_borrowed_bytes'],
        'beside': ['bitset_find_next', 'bitset_find_next_option',
                   'bitset_count', 'bitset_is_full', 'bitset_find_first', 'bitset_find_last',
                   'bitset_find_first_option', 'bitset_find_last_option'],
        'goals': ('frama-c-bitset', 'bitset_'),
        'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']},
    },
    # '87's last part: the own goals left in data/ and semantics/, the
    # author's choice (VERIFY-262).
    'tools/cbmc/hashmap.c': {
        'header': 'data/hashmap/hashmap_impl.h',
        'functions': ['hm_home'],
        'goals': ('frama-c-hashmap', 'hm_'),
        'paths': {'default': []},
    },
    # Every function of data/hashmap/, whether WP leaves it a goal or not, on
    # small maps: which element a call finds (VERIFY-412).
    'tools/cbmc/hashmap_typed.c': {
        'header': 'data/hashmap/hashmap.h',
        'title': 'hashmap_typed',
        'functions': [
            f'hashmap_{f}' for f in (
                'buffer_size', 'init', 'clear', 'len', 'capacity', 'is_empty', 'load_factor',
                'insert', 'get', 'get_or_null', 'contains_key', 'remove', 'iter_next',
                'collect_keys', 'collect_values', 'to_stringbuf')],
        'paths': {'default': []},
        'unwind': '9',      # no loop here turns more often
        # get took over 10 minutes once without SLICE, and 5 seconds with it
        # (VERIFY-436).
        'flags': ['--object-bits', '12', SLICE],
    },
    # The priority queue's order, whatever the comparator: which element is in
    # front, and that no call loses one (VERIFY-416).
    'tools/cbmc/pq_order.c': {
        'header': 'data/priority_queue.h',
        'title': 'pq_order',
        'functions': [
            'pq_heapify', 'pq_push_result', 'pq_push', 'pq_pop_raw', 'pq_pop', 'pq_peek_raw',
            'pq_peek', 'pq_remove_at_result', 'pq_remove_at'],
        'paths': {'default': []},
        'unwind': '8',
        # The loops of the sifts and of heapify, as deep as a heap of seven is and
        # once more: --unwinding-assertions checks that they need no more.
        'flags': ['--unwindset', 'pq_sift_up_.1:4,pq_sift_down_.1:4,pq_heapify.3:5',
                  '--object-bits', '10'],
    },
    'tools/cbmc/array.c': {
        'header': 'data/array.h',
        'instance': {'type': 'int', 'N': '8'},
        'functions': ['array_int_8_equal', 'array_int_8_as_bytes', 'array_int_8_as_cbytes'],
        'beside': ['array_int_8_len', 'array_int_8_size_bytes'],
        'goals': ('frama-c-array', 'array_int_8_'),
        'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']},
    },
    'tools/cbmc/borrow.c': {
        'header': 'semantics/borrow.h',
        'functions': ['borrowed_bytes_eq', 'borrowed_str_eq'],
        'beside': ['borrowed_str_slice'],
        'goals': ('frama-c-borrow', 'borrowed_'),
        'paths': {'default': []},
    },
    'tools/cbmc/vec_fmt.c': {
        'header': 'data/vec/vec_fmt.h',
        'functions': ['vec_int_to_stringbuf_cb'],
        'goals': ('frama-c-vec-fmt', 'vec_int_to_stringbuf'),
        'mangle': ('data/vec/vec_fmt.h', {'type': 'int'}),
        'paths': {'default': []},
    },
    'tools/cbmc/priority_queue.c': {
        'header': 'data/priority_queue.h',
        'functions': ['pq_cmp_'],
        'goals': ('frama-c-priority-queue', 'pq_'),
        'paths': {'default': []},
    },
    'tools/cbmc/vec_slice.c': {
        'header': 'data/vec/vec.h',
        'instance': {'type': 'int'},
        'functions': ['vec_int_as_bytes'],
        'goals': ('cc-vec_slice', 'vec_int_'),
        'paths': {'default': []},
    },
    'tools/cbmc/pq_typed.c': {
        'header': 'data/priority_queue.h',
        'instance': {'type': 'int'},
        'functions': ['pq_int_push', 'pq_int_push_result', 'pq_int_pop', 'pq_int_pop_option',
                      'pq_int_peek', 'pq_int_peek_option'],
        'goals': ('cc-pq', 'pq_int_'),
        'paths': {'default': []},
        # The sifts' own loops, deeper than a heap of 4; --unwinding-assertions
        # checks that they need no more.
        'flags': ['--unwindset', 'pq_sift_up_.1:4,pq_sift_down_.1:4'],
    },
    # algo/'s twenty-one functions, in eight headers: 'more' are the others
    # (VERIFY-370).
    'tools/cbmc/algo.c': {
        'header': 'algo/any_all/any_all_impl.h',
        'more': [f'algo/{m}/{m}_impl.h' for m in ('filter', 'find', 'map', 'reverse', 'search',
                                                  'sort', 'unique')],
        'title': 'algo',
        'paths': {'default': []},
        'unwind': '20',     # no loop here turns more often
        'flags': ['--object-bits', '12'],
    },
    # The nineteen functions algo/'s macros make, at int (VERIFY-374).
    'tools/cbmc/algo_typed.c': {
        'header': 'algo/fold/fold.h',
        'title': 'algo_typed',
        'functions': [
            f'algo_{f}_slice_{"int_int" if f == "map" else "int"}'
            for f in ('any', 'all', 'filter', 'find', 'find_index', 'fold', 'fold_result', 'map',
                      'map_inplace', 'reverse', 'is_palindrome', 'lower_bound', 'upper_bound',
                      'find_sorted', 'binary_search', 'equal_range', 'sort', 'is_sorted', 'unique')],
        'paths': {'default': []},
        'unwind': '8',      # no loop here turns more often
        'flags': ['--object-bits', '12'],
    },
    # The containers that grow in the heap, which no proof reads: each of
    # their functions, on small ones (VERIFY-387).
    'tools/cbmc/dynvec.c': {
        'header': 'data/convenience/dynvec.h',
        'instance': {'type': 'int'},
        'paths': GROWING,
        'flags': ['--malloc-may-fail', '--malloc-fail-null', '--object-bits', '12'],
    },
    'tools/cbmc/smallvec.c': {
        'header': 'data/convenience/smallvec.h',
        'instance': {'type': 'int'},
        'paths': GROWING,
        'flags': ['--malloc-may-fail', '--malloc-fail-null', '--object-bits', '12'],
    },
    'tools/cbmc/dynstring.c': {
        'header': 'data/convenience/dynstring.h',
        'paths': GROWING,
        'flags': ['--malloc-may-fail', '--malloc-fail-null', '--object-bits', '12'],
    },
    # util/'s eleven headers with functions, each loop turned as often as the
    # harnesses' texts need (VERIFY-389).
    'tools/cbmc/crc.c': {
        'header': 'util/crc.h',
        'paths': BOTH,
    },
    'tools/cbmc/file.c': {
        'header': 'util/file.h',
        'paths': BOTH,
        'unwind': '12',
        'flags': ['--object-bits', '12'],
    },
    'tools/cbmc/intern.c': {
        'header': 'util/str/intern.h',
        'paths': BOTH,
        'unwind': '10',
        'flags': ['--object-bits', '12'],
    },
    'tools/cbmc/log.c': {
        'header': 'util/log/log.h',
        'paths': BOTH,
        'unwind': '12',
        'flags': ['--object-bits', '12'],
    },
    'tools/cbmc/parse.c': {
        'header': 'util/parse.h',
        'paths': BOTH,
        'unwind': '8',
    },
    'tools/cbmc/random.c': {
        'header': 'util/random.h',
        'paths': BOTH,
        'unwind': '33',
        # The harnesses' first draw is one that is kept. The loop that draws is
        # the function's second where the contract's check, do and while, is one.
        'flags': ['--unwindset', ','.join(f'random_{f}.{k}:1' for f in (
            'range', 'f32_range', 'f64_range') for k in (0, 1))],
    },
    'tools/cbmc/stopwatch.c': {
        'header': 'util/stopwatch.h',
        'paths': {'default': ['-D_POSIX_C_SOURCE=200809L'],
                  'no_require': ['-D_POSIX_C_SOURCE=200809L', '-DCANON_NO_REQUIRE']},
        'unwind': '4',
    },
    'tools/cbmc/str.c': {
        'header': 'util/str/str.h',
        'paths': BOTH,
        'unwind': '9',
        'flags': ['--malloc-may-fail', '--malloc-fail-null', '--object-bits', '12'],
    },
    'tools/cbmc/str_join.c': {
        'header': 'util/str/str_join.h',
        'paths': BOTH,
        'unwind': '9',
        'flags': ['--malloc-may-fail', '--malloc-fail-null', '--object-bits', '12'],
    },
    'tools/cbmc/str_split.c': {
        'header': 'util/str/str_split.h',
        'paths': BOTH,
        'unwind': '8',
    },
    'tools/cbmc/str_view.c': {
        'header': 'util/str/str_view.h',
        'paths': BOTH,
        'unwind': '8',
    },
}
FLAGS = ['--bounds-check', '--pointer-check', '--signed-overflow-check',
         '--undefined-shift-check', '--div-by-zero-check',
         '--unwind', '65', '--unwinding-assertions']
# The runs solved with Z3 (VERIFY-215, VERIFY-217, VERIFY-219): (unit, path,
# harness).
SOLVERS = {
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u32'): ['--z3'],
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_u32'): ['--z3'],
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul'): ['--z3'],
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u64'): ['--z3'],
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_elem'): ['--z3'],
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_elem_const'): ['--z3'],
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_alloc_array_checked'): ['--z3'],
    # VERIFY-311: Z3 decides in a minute at most what MiniSat takes over 2
    # minutes for, or does not decide in 10.
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_i16'): ['--z3'],
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_u32'): ['--z3'],
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_i32'): ['--z3'],
    # VERIFY-389: a multiplication or a division of 64 bits, the same on both
    # sides of a claim: one term to Z3, two circuits to MiniSat.
    **{('tools/cbmc/random.c', p, f'harness_random_{f}'): ['--z3'] for p in BOTH
       for f in ('u32', 'seed', 'range', 'i32_range')},
    **{('tools/cbmc/stopwatch.c', p, f'harness_stopwatch_{f}'): ['--z3'] for p in BOTH
       for f in ('now_ns_', 'start', 'elapsed_ns', 'elapsed_us', 'elapsed_ms', 'elapsed_sec')},
}
# The runs not run, each with the record that measured them (VERIFY-215).
UNDECIDED = {
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_u64'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_isize'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_isize'): 'VERIFY-215',
    # At i64 as at isize: neither Z3 nor MiniSat in 11 minutes.
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_i64'): 'VERIFY-399',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_i64'): 'VERIFY-399',
    # The 64-bit products: neither MiniSat in 5 minutes nor Z3 in 10.
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_u64'): 'VERIFY-311',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_usize'): 'VERIFY-311',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_i64'): 'VERIFY-311',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_isize'): 'VERIFY-311',
}
# The properties CBMC reports false, each with its record (VERIFY-217):
# (unit, path, harness) -> {property: record}.
SET_ASIDE = {
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_diff'): {'ptr_diff.overflow.1': 'VERIFY-217'},
}
# The functions a path leaves out, each with its record (VERIFY-218):
# (unit, path) -> {function: record}.
ABSENT = {
    ('tools/cbmc/contract.c', 'freestanding'): {'contract_default_handler': 'VERIFY-218'},
    ('tools/cbmc/lifetime.c', 'c11'): {'canon_lifetime_inc64_cas_': 'VERIFY-218'},
    ('tools/cbmc/lifetime.c', 'gnu'): {'canon_lifetime_inc64_cas_': 'VERIFY-218'},
    ('tools/cbmc/lifetime.c', 'plain'): {'canon_lifetime_inc64_cas_': 'VERIFY-218'},
    ('tools/cbmc/arena.c', 'release'): {'arena_stats': 'VERIFY-220'},
    ('tools/cbmc/region.c', 'no_parent'): {'region_set_parent': 'VERIFY-222'},
}
RECORDS = os.path.join(ROOT, 'docs', 'deviations.md')
HARNESS = re.compile(r'^void (harness_(\w+))\(void\)', re.M)
CONTROL = re.compile(r'^void (control_\w+)\(void\)', re.M)
# A name a macro builds with ## counts as its instance's (UNITS' 'instance').
# A function defined at a line's start; its return type may be
# ownership.h's borrowed(T) or owned(T), as array.h's views' are, and then
# the name is the one after it (VERIFY-262), as after smallvec.h's vec and
# types.h's CANON_PRINTF_ (VERIFY-387). algo/'s are of the linkage the
# file that includes them gives (VERIFY-370).
FUNCTION = re.compile(r'^(?:static inline|ALGO_[A-Z_]+_LINKAGE) (?:[^(]|\b(?:borrowed|owned|MANGLE_(?:OPTION|VEC)_TYPE|CANON_PRINTF_)\([^()]*\))*?(?<![\w#])'
                      r'(?!(?:borrowed|owned|MANGLE_(?:OPTION|VEC)_TYPE|CANON_PRINTF_)\()((?:\w|##)+)\(', re.M)
# A name macro of a header's file of names, its default: a #define at a
# line's start, not one a comment shows (VERIFY-260).
MANGLE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(MANGLE_\w+)\(([^)]*)\)[ \t]+([\w#]+)[ \t]*$', re.M)
FAILED_PROPERTY = re.compile(r'^\[(.+?)\] (.*): FAILURE$', re.M)
COUNT = re.compile(r'\*\* (\d+) of (\d+) failed')


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)


def first_line(cmd):
    try:
        r = sh(cmd)
    except OSError:
        return f'{cmd[0]}: not found'
    text = (r.stdout or r.stderr).strip()
    return text.splitlines()[0] if r.returncode == 0 and text else f'{cmd[0]}: not found'


def package(name):
    r = sh(['dpkg-query', '-W', '-f=${Version}', name])
    version = r.stdout.strip() if r.returncode == 0 else ''
    return f'{name} package {version}' if version else f'{name} package: not installed'


def flags_of(unit):
    """FLAGS, the bound of --unwind the unit's own where it has one, for of
    two CBMC takes the first (VERIFY-370); then the unit's own flags."""
    flags = list(FLAGS)
    if 'unwind' in UNITS[unit]:
        flags[flags.index('--unwind') + 1] = UNITS[unit]['unwind']
    return flags + UNITS[unit].get('flags', [])


def versions(unit):
    out = [f'cbmc {first_line([CBMC, "--version"])}', package('cbmc'),
           f'its preprocessor: {first_line(["gcc", "--version"])}']
    if any(k[0] == unit for k in SOLVERS):
        out += [first_line(['z3', '--version']), package('z3')]
    return out


def functions(header, instance=None):
    """The header's functions, each once: one defined in two branches of
    an #if, as contract_set_handler is, counts once. A name a macro builds
    with ##, as DEFINE_SLICE's slice_##type##_from, is its instance's, each
    of the macro's parameters replaced by the value the unit's 'instance'
    gives it: slice_elem_from (VERIFY-227)."""
    with open(os.path.join(ROOT, header), encoding='utf-8') as f:
        names = FUNCTION.findall(f.read())
    names = [''.join((instance or {}).get(part, part) for part in name.split('##'))
             if '##' in name else name for name in names]
    return list(dict.fromkeys(names))


def nowhere(unit):
    """The functions every path of the unit leaves out."""
    left = [set(ABSENT.get((unit, path), {})) for path in UNITS[unit]['paths']]
    return set.intersection(*left) if left else set()


def preprocessed(unit, path):
    """The unit's source on a path, as CBMC preprocesses it."""
    r = sh([CBMC, '--preprocess', *INCLUDES, *UNITS[unit]['paths'][path],
            os.path.join(ROOT, unit)])
    return r.stdout if r.returncode == 0 else None


def harnesses(unit):
    with open(os.path.join(ROOT, unit), encoding='utf-8') as f:
        text = f.read()
    return HARNESS.findall(text), CONTROL.findall(text)


def record_text(rid):
    with open(RECORDS, encoding='utf-8') as f:
        text = f.read()
    m = re.search(rf'(?ms)^## {re.escape(rid)}:.*?(?=^## VERIFY-|\Z)', text)
    return m.group(0) if m else ''


def problems_of(unit):
    """A function of the header without its harness, unless no path
    defines it, a harness of no function or of one no path defines, or a
    SOLVERS, UNDECIDED or SET_ASIDE entry naming no harness or path of the
    unit, an ABSENT entry no function of the header or path; an UNDECIDED
    run whose record does not name its harness, a SET_ASIDE property or an
    ABSENT function whose record does not name it."""
    header, paths = UNITS[unit]['header'], UNITS[unit]['paths']
    funcs = UNITS[unit].get('functions', []) + UNITS[unit].get('beside', []) or [
        fn for h in (header, *UNITS[unit].get('more', []))
        for fn in functions(h, UNITS[unit].get('instance'))]
    found, _ = harnesses(unit)
    named = [fn for _, fn in found]
    names = [name for name, _ in found]
    gone = nowhere(unit)
    out = [f'{fn}: {header} has it, {unit} has no harness_{fn}' for fn in funcs
           if fn not in named and fn not in gone]
    out += [f'harness_{fn}: {header} has no {fn}' for fn in named if fn not in funcs]
    out += [f'harness_{fn}: no path of {unit} defines {fn}' for fn in named if fn in gone]
    for (u, path), left in ABSENT.items():
        for fn, rid in left.items():
            if u != unit:
                continue
            if path not in paths or fn not in funcs:
                out.append(f'ABSENT: {path} {fn} is not a path of {unit} and a function of {header}')
            if f'`{fn}`' not in record_text(rid):
                out.append(f'ABSENT: {path} {fn}: {rid} does not name `{fn}`')
    for table, what in ((SOLVERS, 'SOLVERS'), (UNDECIDED, 'UNDECIDED'), (SET_ASIDE, 'SET_ASIDE')):
        for u, path, name in table:
            if u == unit and (path not in paths or name not in names):
                out.append(f'{what}: {path} {name} is not a path and harness of {unit}')
    for (u, path, name), rid in UNDECIDED.items():
        if u == unit and f'`{name}`' not in record_text(rid):
            out.append(f'UNDECIDED: {path} {name}: {rid} does not name `{name}`')
        if u == unit and (u, path, name) in SOLVERS:
            out.append(f'{path} {name}: both in SOLVERS and UNDECIDED')
        if u == unit and (u, path, name) in SET_ASIDE:
            out.append(f'{path} {name}: both in SET_ASIDE and UNDECIDED')
    for (u, path, name), props in SET_ASIDE.items():
        for prop, rid in props.items():
            if u == unit and f'`{prop}`' not in record_text(rid):
                out.append(f'SET_ASIDE: {path} {name}: {rid} does not name `{prop}`')
    return out, funcs, found


def run_one(unit, path, name):
    """One harness on one path: (verified, failed and total properties,
    failing properties, seconds, how it was solved), its output written to
    OUT. With properties set aside, verified when exactly those fail."""
    start = time.time()
    flags, solver = flags_of(unit), SOLVERS.get((unit, path, name), [])
    ways = [(flags + solver, TIMEOUT)]
    if not solver:
        other = [f for f in flags if f != SLICE] if SLICE in flags else flags + [SLICE]
        ways = [(flags, FIRST), (other, TIMEOUT)]
    stem = os.path.splitext(os.path.basename(unit))[0]
    with open(os.path.join(OUT, f'{stem}-{path}-{name}.log'), 'w', encoding='utf-8') as f:
        for tries, (way, limit) in enumerate(ways, 1):
            cmd = [CBMC, *INCLUDES, *UNITS[unit]['paths'][path], *way, '--function', name,
                   os.path.join(ROOT, unit)]
            p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                                 errors='replace', start_new_session=True)
            try:
                text, timed_out = ''.join(p.communicate(timeout=limit)), False
            except subprocess.TimeoutExpired:
                os.killpg(p.pid, signal.SIGKILL)    # Z3, which CBMC starts, with it
                text, timed_out = ''.join(p.communicate()), True
            f.write(' '.join(cmd) + '\n\n' + text + '\n')
            if not timed_out:
                break
    seconds = round(time.time() - start, 1)
    how = (' '.join(solver) or 'MiniSat') + (' at its second try' if tries == 2 else '')
    counts = COUNT.findall(text)
    failed, total = (int(counts[-1][0]), int(counts[-1][1])) if counts else (None, None)
    aside = SET_ASIDE.get((unit, path, name), {})
    failures = FAILED_PROPERTY.findall(text)
    if aside:
        ids = sorted(p for p, _ in failures)
        verified = not timed_out and bool(counts) and ids == sorted(aside) and failed == len(aside)
        failing = [f'{p}: {d}' for p, d in failures if p not in aside]
        failing += [f'{p}: set aside ({rid}), but it holds' for p, rid in aside.items()
                    if p not in ids]
    else:
        verified = not timed_out and 'VERIFICATION SUCCESSFUL' in text and failed == 0
        failing = [f'{p}: {d}' for p, d in failures]
    if timed_out:
        failing.append('stopped at ' + ', then at '.join(f'{limit} s' for _, limit in ways))
    elif not counts:
        failing.append('no result: ' + (text.strip().splitlines() or ['no output'])[-1])
    return verified, failed, total, failing, seconds, how


def run(unit):
    header = UNITS[unit].get('title') or os.path.basename(UNITS[unit]['header'])
    os.makedirs(OUT, exist_ok=True)
    for v in versions(unit):
        print(v)
    print('Flags: ' + ' '.join(flags_of(unit)))
    problems, funcs, found = problems_of(unit)
    _, controls = harnesses(unit)
    if not controls:
        problems.append(f'{unit} has no control_ harness')
    needed = [CBMC] + (['z3'] if any(k[0] == unit for k in SOLVERS) else [])
    missing = [n for n in needed if not shutil.which(n)]
    if missing:
        print(f'::error title=cbmc {header}::{", ".join(missing)} must be on the PATH')
        return 1
    for path in UNITS[unit]['paths']:
        t0 = time.time()
        verified, rows, undecided, with_z3, aside = 0, [], [], 0, []
        left = ABSENT.get((unit, path), {})
        if left:
            source = preprocessed(unit, path)
            for fn, rid in left.items():
                there = source is None or re.search(rf'\b{re.escape(fn)}\b', source)
                print(f'{path} {fn}: {"DEFINED" if there else "left out"}, '
                      f'{"as the path should not" if there else "as the header does"} ({rid})')
                if there:
                    problems.append(f'{path}: {fn} is in its preprocessed source'
                                    if source is not None else f'{path}: not preprocessed')
        for name, fn in found:
            if fn in left:
                print(f'{path} {name}: not run, {fn} left out ({left[fn]})')
                continue
            if (unit, path, name) in UNDECIDED:
                undecided.append(name)
                print(f'{path} {name}: not run, undecided ({UNDECIDED[(unit, path, name)]})')
                continue
            ok, failed, total, failing, seconds, how = run_one(unit, path, name)
            with_z3 += (unit, path, name) in SOLVERS
            verified += ok
            rows.append((name, ok, seconds))
            props = SET_ASIDE.get((unit, path, name), {})
            print(f'{path} {name}: {"VERIFIED" if ok else "NOT VERIFIED"}'
                  f'{f" but for {len(props)} set aside" if props else ""}, '
                  f'{failed} of {total} properties failed, {how}, {seconds} s')
            for prop, rid in props.items():
                print(f'    set aside: {prop}, CBMC\'s false report ({rid})')
                if ok:
                    aside.append(f'{name}\'s {prop}')
            for line in failing[:5]:
                print('    ' + line)
            if not ok:
                problems.append(f'{path}: {name} not verified' + (f' ({failing[0]})' if failing else ''))
        refuted = []
        for name in controls:
            ok, failed, total, failing, seconds, how = run_one(unit, path, name)
            print(f'{path} {name}: {"VERIFIED" if ok else "refuted"}, '
                  f'{failed} of {total} properties failed, {seconds} s')
            if not ok and failed == 1:
                refuted.append(name)
            else:
                problems.append(f'{path}: {name} not refuted by exactly one property, '
                                f'{failed} failed')
        slowest = max(rows, key=lambda r: r[2]) if rows else ('none', True, 0)
        minutes = (time.time() - t0) / 60
        more = len(UNITS[unit].get('beside', []))
        whose = (f'the {len(funcs) - more} functions whose goals {UNITS[unit]["goals"][0]} leaves unproved'
                 + (f' and of {more} beside' if more else '')
                 if 'goals' in UNITS[unit] else f'its {len(funcs)} functions')
        one = 'one for each of'
        if len(funcs) == 1 and 'goals' in UNITS[unit]:
            whose, one = f'the function whose goals {UNITS[unit]["goals"][0]} leaves unproved', 'one for'
        line = (f'cbmc {header} {path}: {verified} of {len(rows)} '
                f'harness{"" if len(rows) == 1 else "es"} verified, {one} {whose}')
        buts = [f'{len(left)} this path leaves out ({", ".join(left)})'] if left else []
        buts += [f'{len(undecided)} undecided ({", ".join(undecided)})'] if undecided else []
        if buts:
            line += ' but ' + ' and '.join(buts)
        if with_z3:
            line += f'; {with_z3} solved with Z3'
        if aside:
            records = sorted({rid for k, v in SET_ASIDE.items() if k[:2] == (unit, path)
                              for rid in v.values()})
            line += (f'; {len(aside)} propert{"y" if len(aside) == 1 else "ies"} set aside, '
                     f'CBMC\'s false report ({", ".join(aside)}; {", ".join(records)})')
        line += (f'; the control {"refuted" if len(refuted) == len(controls) else "NOT refuted"}; '
                 f'the slowest {slowest[0]}, {slowest[2]} s; {minutes:.1f} minutes')
        print(line)
        print(f'::notice title=cbmc {header} {path}::{line}')
    if problems:
        for p in problems:
            print('  ' + p)
        print(f'::error title=cbmc {header}::{len(problems)} problem(s): ' + '; '.join(problems[:4]))
        return 1
    return 0


def instance_names(unit):
    """The names of the unit's instance, from its header's file of names
    (its 'mangle'): each name macro's first definition, the default, each
    parameter replaced by the value the unit gives it, those with the
    instance's prefix (VERIFY-260). A header with no file of names, a
    module of plain functions as the bitset is, gives its own functions'
    names (VERIFY-261)."""
    prefix = UNITS[unit]['goals'][1]
    if 'mangle' not in UNITS[unit]:
        return {n for n in functions(UNITS[unit]['header'], UNITS[unit].get('instance'))
                if n.startswith(prefix)}
    path, values = UNITS[unit]['mangle']
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        text = f.read()
    names, seen = set(), set()
    for macro, params, body in MANGLE.findall(text):
        if macro in seen:
            continue
        seen.add(macro)
        params = [p.strip() for p in params.split(',')]
        name = ''.join(values.get(part, part) if part in params else part
                       for part in body.split('##'))
        if name.startswith(prefix):
            names.add(name)
    return names


def goal_problems(unit):
    """A unit of the functions whose goals a proof job leaves unproved
    (VERIFY-259): each goal the job pins of the instance, its name with the
    instance's prefix, is the goal of the function whose name is the
    longest of the instance's to begin it (VERIFY-260), and must be a
    listed function's; each listed function must be the instance's, and
    have a pinned goal. The pins are read as 8 · Records reads them."""
    job, prefix = UNITS[unit]['goals']
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import record_coverage   # noqa: E402, the records' own reader of the pins
    here = os.getcwd()
    try:
        os.chdir(ROOT)
        pins = record_coverage.pinned_names()
    finally:
        os.chdir(here)
    names = {re.sub(r'^typed_(cast_)?', '', n) for n, jobs in pins.items() if job in jobs}
    funcs = UNITS[unit]['functions']
    known = instance_names(unit)
    where = UNITS[unit]['mangle'][0] if 'mangle' in UNITS[unit] else UNITS[unit]['header']
    out = [f'{fn}: no name of {where} at its instance' for fn in funcs if fn not in known]
    owned = set()
    for n in sorted(names):
        if not n.startswith(prefix):
            continue
        whose = [fn for fn in known | set(funcs) if n.startswith(fn if fn.endswith('_') else fn + '_')]
        fn = max(whose, key=len) if whose else None
        if fn is None:
            out.append(f'{n}: {job} pins it, and no name of the instance begins it')
        elif fn not in funcs:
            out.append(f'{n}: {job} pins it, a goal of {fn}, which {unit} does not list')
        else:
            owned.add(fn)
    out += [f'{fn}: {job} pins no goal of it' for fn in funcs if fn not in owned]
    return out


def check():
    problems, lines = [], []
    for unit, spec in UNITS.items():
        p, funcs, found = problems_of(unit)
        problems += p
        if not harnesses(unit)[1]:
            problems.append(f'{unit} has no control_ harness')
        if 'goals' in spec:
            problems += goal_problems(unit)
            more = len(spec.get('beside', []))
            lines.append(f'{len(funcs) - more} function{"" if len(funcs) - more == 1 else "s"} of '
                         f'{spec["header"]} whose goals {spec["goals"][0]} leaves unproved, '
                         + (f'{more} beside, ' if more else '') +
                         f'{len(found)} harness{"" if len(found) == 1 else "es"}')
            continue
        lines.append(f'{len(funcs)} functions of {spec.get("title") or spec["header"]}, {len(found)} harnesses')
    if not os.path.exists(os.path.join(HERE, 'README.md')):
        problems.append('tools/cbmc/README.md: no such file')
    for p in problems:
        print('  ' + p)
    aside = sum(len(v) for v in SET_ASIDE.values())
    left = {fn for v in ABSENT.values() for fn in v}
    print(f'cbmc check: {"; ".join(lines)}; {len(SOLVERS)} run(s) with Z3, '
          f'{len(UNDECIDED)} undecided, {aside} propert{"y" if aside == 1 else "ies"} set aside, '
          f'{len(left)} function(s) left out on {sum(len(v) for v in ABSENT.values())} path(s); '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv == ['check']:
        return check()
    if len(argv) == 2 and argv[0] == 'run' and argv[1] in UNITS:
        return run(argv[1])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
