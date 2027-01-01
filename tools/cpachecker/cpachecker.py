#!/usr/bin/env python3
"""
cpachecker.py -- tools/cbmc/'s harnesses under CPAchecker, a second model
checker (VERIFY-229 to VERIFY-247).

CBMC (tools/cbmc/) unrolls each loop to a bound and decides a claim with a
SAT solver. CPAchecker reaches its verdicts by other methods, predicate
abstraction, k-induction and interpolation among them, in a portfolio its
default configuration chooses; it shares no code with CBMC. Where both
report a claim true, two tools built apart vouch for it. CPAchecker reads
the harnesses CBMC reads, unchanged: each unit of tools/cbmc/ is
preprocessed here with shim.h first, which writes CBMC's idioms in
SV-COMP's, and each harness_<function> and the unit's control_false_claim
is CPAchecker's entry function in turn:

    tools/cbmc/bits.c     core/primitives/bits.h's eighteen functions, on
                          the fallback WP proves (CANON_BITS_FORCE_FALLBACK);
                          and on GCC's builtins, measured (VERIFY-235), held
                          (VERIFY-236) but the seven SET_ASIDE names
    tools/cbmc/checked.c  core/primitives/checked.h's thirty, on the
                          fallback WP proves (CANON_CHECKED_FORCE_FALLBACK),
                          measured (VERIFY-231), held (VERIFY-232) but
                          the three UNDECIDED names; and on GCC's
                          builtins, measured (VERIFY-235), held
                          (VERIFY-236) but the four UNDECIDED names
    tools/cbmc/compare.c  core/primitives/compare.h's twenty-four, its one
                          path, no builtin, measured (VERIFY-233), held
                          (VERIFY-234)
    tools/cbmc/ptr.c      core/primitives/ptr.h's twenty-one, its one
                          path, measured (VERIFY-240), held (VERIFY-241)
    tools/cbmc/contract.c core/primitives/contract.h's three, hosted and
                          freestanding (CANON_FREESTANDING), which leaves
                          contract_default_handler and its harness out,
                          measured (VERIFY-240), held (VERIFY-241) but the
                          three OVERFLOW_UNDECIDED names
    tools/cbmc/lifetime.c core/primitives/lifetime.h's one, at the three
                          levels of its ladder a GCC build reaches: c11,
                          C11's atomics (-std=c11), gnu, GCC's __atomic,
                          and plain (CANON_LIFETIME_NO_ATOMICS), each under
                          CANON_LIFETIME_DEBUG; its counter, a static,
                          starts at its initializer, 1, here, where
                          CBMC's --nondet-static starts it anywhere;
                          measured (VERIFY-240),
                          plain held (VERIFY-241), its control too
                          (VERIFY-384); c11 and gnu measured, where
                          CPAchecker stops with an exception

    tools/cbmc/algo.c     algo/'s eight *_impl.h, measured (VERIFY-371);
                          its overflow check held (VERIFY-373)
    tools/cbmc/algo_typed.c
                          the nineteen functions algo/'s macros make, at
                          int, measured (VERIFY-375); its overflow
                          check held (VERIFY-377)
    tools/cbmc/crc.c, file.c, intern.c, parse.c, random.c, stopwatch.c,
    str.c, str_join.c, str_split.c, str_view.c
                          util/'s headers with functions but log.h, whose
                          list of arguments CPAchecker does not read, as
                          built, measured (VERIFY-391); the overflow check
                          held, eight harnesses left out, and parse.c's
                          claims (VERIFY-394); random.c's and stopwatch.c's
                          claims, five left out (VERIFY-398)
    tools/cbmc/saturating.c, option.c, result.c, borrow.c, array.c,
    bitset.c, vec.c, vec_slice.c, vec_fmt.c, hashmap.c,
    priority_queue.c, pq_typed.c
                          core/primitives/saturating.h's, and semantics/'s
                          and data/'s where CBMC checks a function that WP
                          leaves a goal, on CBMC's paths, bitset.c on
                          bits.h's own code for GCC's builtins, measured
                          (VERIFY-434); held, the claims of six of them,
                          five harnesses of saturating.c left out and one of
                          array.c set aside, and the overflow check of all but
                          vec.c, which CPAchecker could not read
                          (VERIFY-437). Not taken: hashmap_typed.c and
                          pq_order.c, whose hash and order are any function,
                          which SV-COMP has no word for; nor dynvec.c,
                          smallvec.c and dynstring.c, most of whose claims
                          ask for an object's size

    tools/cbmc/memory.c, arena.c, pool.c, region.c, slice.c, ownership.c
                          core/memory.h's, core/arena.h's, core/pool.h's,
                          core/region.h's, core/slice.h's and
                          core/ownership.h's, on CBMC's paths, measured
                          (VERIFY-242); arena.c's and pool.c's release
                          held (VERIFY-243) but the UNDECIDED and
                          CLAIMS_UNDECIDED names; and arena.c's, pool.c's
                          and region.c's debug without atomics,
                          debug_plain (CANON_LIFETIME_NO_ATOMICS, as
                          lifetime.c's plain), measured (VERIFY-243),
                          where CBMC's debug, GCC's __atomic, stops
                          CPAchecker; arena.c's and pool.c's held
                          (VERIFY-244) as their release; ownership.c
                          held (VERIFY-244); slice.c and memory.c
                          measured under predicate analysis too
                          (ANALYZED, VERIFY-244); region.c's overflow
                          check held on its five paths without atomics,
                          its claims check measured, a job per path
                          (VERIFY-245); region.c's claims check held on
                          those five paths, slice.c and memory.c held
                          under predicate analysis (ANALYZED_HELD) and
                          their overflow checks held (OVERFLOW_HELD), but
                          what reached 900 s of CPU, or a TRUE past 600 s,
                          and CPAchecker's false reports (VERIFY-247);
                          memory.c's malloc fails as it may under CBMC's
                          --malloc-may-fail, not as CPAchecker's may

A path runs the harnesses and the control its preprocessed source
defines; the notice names those it leaves out (VERIFY-240). An entry
that uses a primitive of CBMC's own shim.h does not map is not run, and
the notice names it with them (VERIFY-242). "--budget MINUTES" gives a
step a budget: past it, no run starts, and the notice names those not
run (VERIFY-242); a held run it skips fails the step (VERIFY-243). Every
path's controls run before any path's harnesses, so that a budget spent
skips no control (VERIFY-244, VERIFY-245). "--path P" runs one path of a
unit, so that a job runs it alone, with a budget of its own
(VERIFY-245). A run without a verdict shows the first line that says
why, CPAchecker's "Error: ..." or a Java exception's, or else its last
line (VERIFY-241), and for an exception its first frames (VERIFY-243). A
control not refuted where it should be shows CPAchecker's warnings
(VERIFY-243).

CPAchecker 4.3 is not in Ubuntu's archive: 19 · CPAchecker takes its
archive from its Zenodo record, 24339049, its SHA-256 pinned there, the
one VERIFY-229's run 1 measured against the record's MD5, and keeps it in
the Actions cache by that SHA-256 (the author's choice, 2026-12-11).
CPAchecker runs on the runner's Java: Temurin 25, or 21 where the runner
has no 25.

"run" gives CPAchecker each harness of a unit on each of its paths, with
its default configuration and specification, "Assertion": no call of
__assert_fail reachable, which shim.h makes of each failed
__CPROVER_assert. At x86_64's LP64 (--64), within LIMIT of CPU time, for
all the analyses CPAchecker runs side by side, SV-COMP's 900 s (VERIFY-230,
the author's choice), but a harness LIMITS gives more, and HEAP of Java
heap a harness. A harness's verdict
is CPAchecker's "Verification result": TRUE, no failed claim reachable;
FALSE, one is; UNKNOWN, undecided; or none, CPAchecker having stopped
without one. Each run's CPU time, CPAchecker's and its children's, is
reported beside its wall time (VERIFY-231).

Each harness must be TRUE and each control FALSE at its claim (below),
but a harness MEASURED names, and every harness and control of a unit, or
of a path of it, whose entry names the record that measures it: their
verdicts are reported and hold nothing, until the record's successor pins
them. With --report-only nothing holds: run 1 measured so (VERIFY-229).
A harness UNDECIDED names is not run: CPAchecker left it UNKNOWN, at its
900 s or as an incomplete analysis, as the record it names measured, and
the notice names it, as cbmc.py's undecided runs are (VERIFY-232, the
author's choice). A harness CLAIMS_UNDECIDED names is not run by "run"
alone: UNKNOWN there, TRUE under the signed-overflow analysis, which
still runs it (VERIFY-243, the author's choice). A harness
SET_ASIDE names is CPAchecker's false report, FALSE where CBMC verifies
it, as the record it names measured; it is run and set aside strictly, as
cbmc.py's SET_ASIDE properties are: it must be FALSE at its claim, and
TRUE, or no verdict, is a problem, the entry stale (VERIFY-236, the
author's choice).

Where a FALSE falls is reported beside it (VERIFY-236), and held
(VERIFY-237): at its claim, the description of one of its entry
function's __CPROVER_assert, or of a function of its unit it names, the
handler it sets among them (VERIFY-240), which shim.h passes to
__assert_fail and CPAchecker names, "Condition "..." failed", and at each other condition
CPAchecker names with it; or at those others, not its claim, which fails
a control or a harness set aside. checked.h's control is FALSE at its
claim and, named first, at checked.h's own assertion in checked_add_u8,
"(result) != (void*)0", which no path from it fails: a false report
beside the right one. Until VERIFY-236 a verdict's line was cut at 160
characters, within that first condition, and VERIFY-235 read it as the
only one named.

"overflow" runs each harness of each path, but those UNDECIDED names,
under CPAchecker's own signed-overflow analysis, --predicateAnalysis--
overflow with its configuration's specification, the check CBMC makes
with --signed-overflow-check; and a control appended to each preprocessed
source, cpachecker_overflow_control, whose a + 1 overflows where a is
INT_MAX. Measured (VERIFY-238), it is held (VERIFY-239, the author's
choice): each harness must be TRUE, and the control FALSE at its line,
"integer overflow in line N" where N is its a + 1's. It leaves out the
harnesses OVERFLOW_UNDECIDED names too, contract.c's three it measured
UNKNOWN (VERIFY-241, the author's choice). A control CONTROLS_OUT names
is not run, and its notice says "left out": none since VERIFY-384.
Until then lifetime.c's on plain, whose claim held from the counter's
initializer (VERIFY-241, the author's choice).

"run --analysis NAME" runs a unit ANALYZED names under that configuration
of ANALYSES, not the default, measured, every harness and the control
but those of CBMC's own primitives, its notices titled ", NAME analysis",
a comma GitHub reads only escaped (VERIFY-245): slice.c and memory.c
under predicate analysis, --predicateAnalysis (VERIFY-244, the author's
choice), told to handle memcpy, memmove and memset (VERIFY-245, the
author's choice). A unit ANALYZED_HELD names is held there as the
default configuration's are, each harness TRUE and the control FALSE at
its claim, but the harnesses UNDECIDED_UNDER names, not run, and those
SET_ASIDE_UNDER names, each held FALSE at its claim (VERIFY-247, the
author's choice). K-induction was asked once, and decided little more than
the default (VERIFY-434, VERIFY-437). "--limit SECONDS" gives each run of a
measurement that much CPU time, not SV-COMP's 900 s.

    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bits.c --tool DIR [--report-only]
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/slice.c --tool DIR --analysis predicate
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/region.c --tool DIR --path default --budget 180
    python3 tools/cpachecker/cpachecker.py run tools/cbmc/bitset.c --tool DIR --analysis predicate --limit 300
    python3 tools/cpachecker/cpachecker.py overflow tools/cbmc/bits.c --tool DIR
    python3 tools/cpachecker/cpachecker.py check

DIR is where CPAchecker's archive is unpacked. "run" and "overflow" write
each unit's preprocessed source and each harness's output to
cpachecker_out/, run from the repository's root. "check" is 8 · Records': each MEASURED entry a path
and a harness of its unit, and its record naming the harness; each unit
measured, its record naming it; each UNDECIDED, CLAIMS_UNDECIDED,
SET_ASIDE, OVERFLOW_UNDECIDED and LIMITS entry likewise; each ANALYZED
entry a unit and an analysis, and each OVERFLOW_HELD entry a unit and a
path it measures, its record naming the unit; each ANALYZED_HELD entry
one ANALYZED names, its record naming the unit, and each UNDECIDED_UNDER
and SET_ASIDE_UNDER entry a harness of a path of a unit held under that
analysis, its record naming the harness.
"""
import glob
import os
import re
import resource
import subprocess
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SHIM = os.path.join(HERE, 'shim.h')
OUT = 'cpachecker_out'
JAVAS = ('25', '21')     # the runner's Temurin, newest first
LIMIT = '900s'           # CPU time a harness, CPAchecker's --timelimit: SV-COMP's
HEAP = '6000M'
WALL = 2                 # times its CPU limit, the wall time a harness, should CPAchecker's not stop it
UNITS = {
    'tools/cbmc/bits.c': {
        'header': 'core/primitives/bits.h',
        'paths': {'fallback': ['-DCANON_BITS_FORCE_FALLBACK'], 'builtins': []},
    },
    'tools/cbmc/checked.c': {
        'header': 'core/primitives/checked.h',
        'paths': {'fallback': ['-DCANON_CHECKED_FORCE_FALLBACK'], 'builtins': []},
    },
    'tools/cbmc/compare.c': {
        'header': 'core/primitives/compare.h',
        'paths': {'portable': []},
    },
    'tools/cbmc/ptr.c': {
        'header': 'core/primitives/ptr.h',
        'paths': {'portable': []},
    },
    'tools/cbmc/contract.c': {
        'header': 'core/primitives/contract.h',
        'paths': {'hosted': [], 'freestanding': ['-DCANON_FREESTANDING']},
    },
    'tools/cbmc/lifetime.c': {
        'header': 'core/primitives/lifetime.h',
        'paths': {'c11': ['-DCANON_LIFETIME_DEBUG', '-std=c11'],
                  'gnu': ['-DCANON_LIFETIME_DEBUG'],
                  'plain': ['-DCANON_LIFETIME_DEBUG', '-DCANON_LIFETIME_NO_ATOMICS']},
        'measured': {'c11': 'VERIFY-240', 'gnu': 'VERIFY-240'},
    },
    'tools/cbmc/memory.c': {
        'header': 'core/memory.h',
        'paths': {'hosted': []},
        'measured': 'VERIFY-242',
    },
    'tools/cbmc/arena.c': {
        'header': 'core/arena.h',
        'paths': {'release': [], 'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG'],
                  'debug_plain': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG',
                                  '-DCANON_LIFETIME_NO_ATOMICS']},
        'measured': {'debug': 'VERIFY-242'},
    },
    'tools/cbmc/pool.c': {
        'header': 'core/pool.h',
        'paths': {'release': [], 'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG'],
                  'debug_plain': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG',
                                  '-DCANON_LIFETIME_NO_ATOMICS']},
        'measured': {'debug': 'VERIFY-242'},
    },
    'tools/cbmc/region.c': {
        'header': 'core/region.h',
        'paths': {'default': [], 'ndebug': ['-DNDEBUG'], 'strict': ['-DNDEBUG', '-DCANON_STRICT'],
                  'no_parent': ['-DCANON_NO_REGION_PARENT'],
                  'debug': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG'],
                  'debug_plain': ['-DCANON_ARENA_DEBUG', '-DCANON_LIFETIME_DEBUG',
                                  '-DCANON_LIFETIME_NO_ATOMICS']},
        'measured': {'debug': 'VERIFY-242'},
    },
    'tools/cbmc/slice.c': {
        'header': 'core/slice.h',
        'paths': {'default': [], 'ndebug': ['-DNDEBUG'], 'odd': ['-DSLICE_ELEM_ODD']},
        'measured': 'VERIFY-242',
    },
    'tools/cbmc/ownership.c': {
        'header': 'core/ownership.h',
        'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']},
    },
    'tools/cbmc/algo.c': {
        'header': 'algo',     # its eight *_impl.h
        'paths': {'default': []},
        'measured': 'VERIFY-371',
    },
    'tools/cbmc/algo_typed.c': {
        'header': 'algo',     # the nineteen its macros make, at int
        'title': 'algo_typed',
        'paths': {'default': []},
        'measured': 'VERIFY-375',
    },
    # saturating.h's thirty, and above core/ the functions that WP leaves a goal
    # of its own: measured by VERIFY-434, held since VERIFY-437 but for those of
    # whose claims the default configuration says nothing, or finds a false one
    # true (OVERFLOW_HELD has their other check).
    'tools/cbmc/saturating.c': {'header': 'core/primitives/saturating.h', 'paths': {'portable': []}},
    **{f'tools/cbmc/{u}.c': {'header': h, 'title': u, 'paths': {'default': []}}
       for u, h in (('option', 'semantics/option/option.h'), ('result', 'semantics/result/result.h'),
                    ('hashmap', 'data/hashmap/hashmap_impl.h'),
                    ('priority_queue', 'data/priority_queue.h'))},
    'tools/cbmc/array.c': {'header': 'data/array.h', 'title': 'array',
                           'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']}},
    **{f'tools/cbmc/{u}.c': {'header': h, 'title': u, 'paths': {'default': []}, 'measured': 'VERIFY-434'}
       for u, h in (('borrow', 'semantics/borrow.h'), ('vec_slice', 'data/vec/vec.h'),
                    ('vec_fmt', 'data/vec/vec_fmt.h'), ('pq_typed', 'data/priority_queue.h'))},
    'tools/cbmc/vec.c': {'header': 'data/vec/vec.h', 'title': 'vec', 'measured': 'VERIFY-434',
                         'paths': {'default': [], 'no_require': ['-DCANON_NO_REQUIRE']}},
    # On bits.h's own code: of what GCC's builtins give CPAchecker is wrong (SET_ASIDE).
    'tools/cbmc/bitset.c': {'header': 'data/bitset.h', 'title': 'bitset', 'measured': 'VERIFY-434',
                            'paths': {'default': ['-DCANON_BITS_FORCE_FALLBACK'],
                                      'no_require': ['-DCANON_BITS_FORCE_FALLBACK', '-DCANON_NO_REQUIRE']}},
    # util/'s, a unit a header, as built (VERIFY-391): parse.c held, both
    # checks (VERIFY-394), and random.c and stopwatch.c, but for five claims
    # (VERIFY-398); the others' overflow check (OVERFLOW_HELD). Their claims it
    # does not decide.
    # log.c is not here: CPAchecker stops at va_list, an exception of its own.
    'tools/cbmc/parse.c': {'header': 'util/parse.h', 'paths': {'default': []}},
    'tools/cbmc/random.c': {'header': 'util/random.h', 'paths': {'default': []}},
    'tools/cbmc/stopwatch.c': {'header': 'util/stopwatch.h', 'paths': {'default': []}},
    **{f'tools/cbmc/{os.path.basename(h)[:-2]}.c': {'header': f'util/{h}', 'paths': {'default': []},
                                                    'measured': 'VERIFY-391'}
       for h in ('crc.h', 'file.h', 'str/intern.h', 'str/str.h', 'str/str_join.h', 'str/str_split.h',
                 'str/str_view.h')},
}
# The harnesses given more CPU time than LIMIT, each with its limit and the
# record that gives it: (unit, path, harness) -> (limit, record).
# harness_bits_popcount used 734.8 to 826.6 s of 900 in three runs; the
# author gave it twice SV-COMP's limit (VERIFY-234). pool.c's
# harness_pool_reset_secure, on debug_plain, used 398.3 to 897.9 s in 19
# runs, TRUE in each, and reached 900 in the 20th (VERIFY-378). region.c's
# harness_region_attach_arena, TRUE in each of 15 runs, used 176.5 to 334.7
# s on default, 351.8 to 601.6 on ndebug and 335.7 to 465.2 on no_parent;
# with VERIFY-384's change to the unit, none of it in that harness, 713.1,
# 207.2 and 158.0 on strict, and it reached 900 on no_parent (VERIFY-385).
# That record changes the unit again, and pool_reset_secure, which clears the
# whole region now: so harness_region_register, which used 403.2 to 599.2 s
# on strict, and pool.c's harness_pool_reset_secure on release have 1800 s too.
# Its run: 674.0 s on no_parent, 1000.2 on ndebug, 805.4 and 909.7 for those
# two; three others reached 1800, and CLAIMS_UNDECIDED has them (VERIFY-386).
# The next run of pool.c's on release, the same source, used 1633.9: it has
# 3000 s (VERIFY-387).
LIMITS = {
    ('tools/cbmc/bits.c', 'fallback', 'harness_bits_popcount'): ('1800s', 'VERIFY-234'),
    ('tools/cbmc/pool.c', 'debug_plain', 'harness_pool_reset_secure'): ('1800s', 'VERIFY-378'),
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_attach_arena'): ('1800s', 'VERIFY-385'),
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_attach_arena'): ('1800s', 'VERIFY-385'),
    ('tools/cbmc/region.c', 'strict', 'harness_region_register'): ('1800s', 'VERIFY-385'),
    ('tools/cbmc/pool.c', 'release', 'harness_pool_reset_secure'): ('3000s', 'VERIFY-387'),
}
# The harnesses not run, in either check, each with the record that
# measured it UNKNOWN, at 900 s of CPU or as an incomplete analysis:
# (unit, path, harness) -> record. checked.c's 64-bit multiplications,
# checked against a 128-bit product, which CBMC leaves undecided too
# (VERIFY-215; cbmc.py's UNDECIDED); on GCC's builtins, those and
# harness_checked_mul_u32, through __builtin_mul_overflow, which CBMC
# decides there but harness_checked_mul_isize (VERIFY-236, the author's
# choice). arena.c's two allocations of zero bytes and pool.c's
# harness_pool_get_const, "incomplete analysis" within 8 s in both checks
# (VERIFY-242; VERIFY-243, the author's choice).
UNDECIDED = {
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul'): 'VERIFY-231',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_u64'): 'VERIFY-231',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_isize'): 'VERIFY-231',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul'): 'VERIFY-235',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u32'): 'VERIFY-235',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u64'): 'VERIFY-235',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_isize'): 'VERIFY-235',
    # The product at i64 is the one at isize where CPAchecker runs, x86-64.
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_i64'): 'VERIFY-399',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_i64'): 'VERIFY-399',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_alloc_zero'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_alloc_aligned_zero'): 'VERIFY-242',
    ('tools/cbmc/pool.c', 'release', 'harness_pool_get_const'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_alloc_zero'): 'VERIFY-243',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_alloc_aligned_zero'): 'VERIFY-243',
    ('tools/cbmc/pool.c', 'debug_plain', 'harness_pool_get_const'): 'VERIFY-243',
    # Two products of 64 bits: UNKNOWN at 300 s in both checks, and CBMC does
    # not decide them either. WP proves them.
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_i64'): 'VERIFY-437',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_isize'): 'VERIFY-437',
}
# The harnesses the claims check does not run, each with the record that
# measured it UNKNOWN there, and TRUE under the signed-overflow analysis,
# which still runs it: (unit, path, harness) -> record. arena.c's four
# other allocations, "incomplete analysis" within 11 s; pool.c's
# harness_pool_init, UNKNOWN at its 900 s, and its two allocations of zero
# bytes, within 5 s (VERIFY-242; VERIFY-243, the author's choice).
# region.c's on its five paths without atomics that two runs, on the same
# input, left UNKNOWN at 900 s of CPU, or found TRUE past 600 s in one,
# harness_region_register on ndebug and debug_plain, whose CPU times moved
# between 0.60 and 1.38 times from run to run (VERIFY-245, VERIFY-246;
# VERIFY-247, the author's choice). Since VERIFY-385's change to the unit three
# more, UNKNOWN at 1800 s: harness_region_attach_arena on default and strict,
# and harness_region_register on no_parent (VERIFY-386). Of random.c, a number
# drawn from a range, and of stopwatch.c, a time in microseconds or milliseconds:
# UNKNOWN at 900 s, or not begun when the unit's time was spent on the one before
# (VERIFY-394, VERIFY-398). CBMC verifies them. Of saturating.c, three products,
# UNKNOWN at 300 s, of which CBMC verifies the one of 16 bits and WP proves all.
CLAIMS_UNDECIDED = {
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_u64'): 'VERIFY-437',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_usize'): 'VERIFY-437',
    ('tools/cbmc/saturating.c', 'portable', 'harness_saturating_mul_i16'): 'VERIFY-437',
    ('tools/cbmc/random.c', 'default', 'harness_random_i32_range'): 'VERIFY-398',
    ('tools/cbmc/random.c', 'default', 'harness_random_f32_range'): 'VERIFY-398',
    ('tools/cbmc/random.c', 'default', 'harness_random_f64_range'): 'VERIFY-398',
    ('tools/cbmc/stopwatch.c', 'default', 'harness_stopwatch_elapsed_us'): 'VERIFY-398',
    ('tools/cbmc/stopwatch.c', 'default', 'harness_stopwatch_elapsed_ms'): 'VERIFY-398',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_alloc'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_alloc_aligned'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_try_alloc'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'release', 'harness_arena_try_alloc_aligned'): 'VERIFY-242',
    ('tools/cbmc/pool.c', 'release', 'harness_pool_init'): 'VERIFY-242',
    ('tools/cbmc/pool.c', 'release', 'harness_pool_alloc_zero'): 'VERIFY-242',
    ('tools/cbmc/pool.c', 'release', 'harness_pool_try_alloc_zero'): 'VERIFY-242',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_alloc'): 'VERIFY-243',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_alloc_aligned'): 'VERIFY-243',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_try_alloc'): 'VERIFY-243',
    ('tools/cbmc/arena.c', 'debug_plain', 'harness_arena_try_alloc_aligned'): 'VERIFY-243',
    ('tools/cbmc/pool.c', 'debug_plain', 'harness_pool_init'): 'VERIFY-243',
    ('tools/cbmc/pool.c', 'debug_plain', 'harness_pool_alloc_zero'): 'VERIFY-243',
    ('tools/cbmc/pool.c', 'debug_plain', 'harness_pool_try_alloc_zero'): 'VERIFY-243',
    ('tools/cbmc/region.c', 'default', 'harness_region_begin'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_end'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_attach_arena'): 'VERIFY-386',
    ('tools/cbmc/region.c', 'default', 'harness_region_register'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_set_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_id'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_is_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_has_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_hook_count'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_assert_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'default', 'harness_region_assert_borrow_valid'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_begin'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_end'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_register'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_set_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_id'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_is_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_has_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'ndebug', 'harness_region_hook_count'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_begin'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_end'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_attach_arena'): 'VERIFY-386',
    ('tools/cbmc/region.c', 'strict', 'harness_region_set_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_id'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_is_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_has_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_hook_count'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_assert_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'strict', 'harness_region_assert_borrow_valid'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_begin'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_end'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_register'): 'VERIFY-386',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_id'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_is_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_hook_count'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_assert_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'no_parent', 'harness_region_assert_borrow_valid'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_begin'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_end'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_attach_arena'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_register'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_set_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_id'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_is_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_has_parent'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_hook_count'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_assert_open'): 'VERIFY-247',
    ('tools/cbmc/region.c', 'debug_plain', 'harness_region_assert_borrow_valid'): 'VERIFY-247',
}
# The units also measured under another of CPAchecker's configurations
# than its default, "run --analysis NAME": (unit, analysis) -> record. The
# default selects its value analysis for slice.c and memory.c, which takes
# the object malloc gives for an unknown value and finds slice.c's
# control TRUE and memory.c's UNKNOWN (VERIFY-243); its predicate
# analysis, which the overflow check runs, models malloc's objects
# (VERIFY-244, the author's choice), and memcpy, memmove and memset once
# told, as its own error on memory.c says (VERIFY-245, the author's
# choice). Measured, every harness but those of CBMC's own primitives,
# under SV-COMP's 900 s.
# K-induction unwinds a program as far as its loops turn, as CBMC does.
# VERIFY-434 measured it on algo/, on seven of util/'s units and on those of
# semantics/ and data/. Where it refuted the unit's control it decided what
# the default had, and two claims of str.h more; it called five claims of
# util/ false that CBMC verifies; and it found the controls of option.c,
# result.c, borrow.c and intern.c true, so that its TRUE says nothing there.
# Of algo/'s forty claims it decided none, and the predicate analysis,
# measured there too, none either. Neither is asked there again. The predicate
# analysis is asked of six units of semantics/ and data/, where the default
# gave no answer that counts (VERIFY-437).
MEMCPY = ('--option', 'cpa.predicate.enableMemoryAssignmentFunctions=true')
ANALYSES = {'predicate': ('--predicateAnalysis', *MEMCPY)}
ANALYZED = {
    ('tools/cbmc/slice.c', 'predicate'): 'VERIFY-244',
    ('tools/cbmc/memory.c', 'predicate'): 'VERIFY-244',
    **{(f'tools/cbmc/{u}.c', 'predicate'): 'VERIFY-437'
       for u in ('borrow', 'bitset', 'vec', 'vec_slice', 'vec_fmt', 'pq_typed')},
}
# The paths a unit measures whose signed-overflow check is held all the
# same, each harness TRUE and the control FALSE at its line: (unit, path)
# -> record. region.c's five paths without GCC's atomics were, from
# VERIFY-245, until VERIFY-247 held their claims check too. slice.c's
# three and memory.c's one, every harness TRUE there in each run since
# VERIFY-242's; their claims check under the default configuration stays
# measured, which finds slice.c's control TRUE and memory.c's UNKNOWN
# (VERIFY-243; VERIFY-247, the author's choice).
OVERFLOW_HELD = {
    ('tools/cbmc/slice.c', 'default'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted'): 'VERIFY-247',
    # algo/'s 21, measured TRUE (VERIFY-372).
    ('tools/cbmc/algo.c', 'default'): 'VERIFY-373',
    # The macros' 19, measured TRUE (VERIFY-376).
    ('tools/cbmc/algo_typed.c', 'default'): 'VERIFY-377',
    # util/'s, measured TRUE by VERIFY-391's push but where OVERFLOW_UNDECIDED says.
    **{(f'tools/cbmc/{u}.c', 'default'): 'VERIFY-394'
       for u in ('crc', 'file', 'intern', 'str', 'str_join', 'str_split', 'str_view')},
    # semantics/'s and data/'s, measured TRUE (VERIFY-434).
    **{(f'tools/cbmc/{u}.c', 'default'): 'VERIFY-437'
       for u in ('borrow', 'bitset', 'vec_slice', 'vec_fmt', 'pq_typed')},
    ('tools/cbmc/bitset.c', 'no_require'): 'VERIFY-437',
}
# The units held under an analysis ANALYZED names, each with the record
# that holds it: (unit, analysis) -> record. Each harness run there must
# be TRUE, and the control FALSE at its claim, but those UNDECIDED_UNDER
# and SET_ASIDE_UNDER name. slice.c and memory.c under predicate analysis,
# where two runs on the same input gave the same verdicts (VERIFY-245,
# VERIFY-246; VERIFY-247, the author's choice).
ANALYZED_HELD = {
    ('tools/cbmc/slice.c', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'predicate'): 'VERIFY-247',
}
# The harnesses a unit held under an analysis does not run there, each
# with the record that leaves it out: (unit, path, harness, analysis) ->
# record. Under predicate analysis, slice.c's four that two runs left
# UNKNOWN at 900 s, and harness_str_from_cstr, UNKNOWN within 30 s; on
# odd, harness_slice_elem_get, without a verdict within 45 s, and
# harness_slice_elem_get_unchecked, UNKNOWN within 150 s; memory.c's ten
# UNKNOWN, two of them within 10 s, and three without a verdict at the
# time limit (VERIFY-245, VERIFY-246; VERIFY-247, the author's choice).
UNDECIDED_UNDER = {
    ('tools/cbmc/slice.c', 'default', 'harness_bytes_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'default', 'harness_str_from_cstr', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'default', 'harness_str_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'default', 'harness_str_starts_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'default', 'harness_str_ends_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_bytes_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_str_from_cstr', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_str_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_str_starts_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_str_ends_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_bytes_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_str_from_cstr', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_str_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_str_starts_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_str_ends_with', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_slice_elem_get', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'odd', 'harness_slice_elem_get_unchecked', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_align_to', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_is_aligned', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_get_alignment', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_zero', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_secure_zero', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_set', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_compare', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_equal', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_is_all', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_is_zero', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_equal_bytes', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_is_zero_bytes', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_secure_zero_bytes', 'predicate'): 'VERIFY-247',
}
# The harnesses set aside strictly under an analysis, CPAchecker's false
# reports there, each with the record that sets it aside: (unit, path,
# harness, analysis) -> record. Each is run and must be FALSE at its
# claim, as SET_ASIDE's are. Under predicate analysis, slice.c's two that
# compare a copied element's bytes with its source's, on default and
# ndebug, and memory.c's five that compare bytes memcpy or memmove wrote:
# FALSE where CBMC verifies each (VERIFY-244 to VERIFY-246; VERIFY-247,
# the author's choice).
SET_ASIDE_UNDER = {
    ('tools/cbmc/slice.c', 'default', 'harness_slice_elem_get', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'default', 'harness_slice_elem_get_unchecked', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_slice_elem_get', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/slice.c', 'ndebug', 'harness_slice_elem_get_unchecked', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_copy', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_move', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_swap', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_swap_buf', 'predicate'): 'VERIFY-247',
    ('tools/cbmc/memory.c', 'hosted', 'harness_mem_move_bytes', 'predicate'): 'VERIFY-247',
}
# "--path P" runs one path of a unit, so that a job runs it alone, with a
# budget of its own (VERIFY-245).
ONLY_PATH = None
# The harnesses set aside strictly, CPAchecker's false reports, each with
# the record that measured it FALSE where CBMC verifies it: (unit, path,
# harness) -> record. Each is run and must be FALSE; TRUE, or no verdict,
# is a problem, the entry stale. bits.c's seven on GCC's builtins that
# reach __builtin_clzll, __builtin_ctzll or __builtin_bswap16 to
# __builtin_bswap64, each FALSE at its claim of what the builtin returns,
# which CBMC verifies there (VERIFY-214, VERIFY-235; VERIFY-236, the
# author's choice). array.c's equal, on both paths: the function asks
# memcmp, whose answer is any number to CPAchecker (VERIFY-437).
SET_ASIDE = {
    ('tools/cbmc/array.c', 'default', 'harness_array_int_8_equal'): 'VERIFY-437',
    ('tools/cbmc/array.c', 'no_require', 'harness_array_int_8_equal'): 'VERIFY-437',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_clz'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_ctz'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_ffs'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_fls'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_bswap16'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_bswap32'): 'VERIFY-235',
    ('tools/cbmc/bits.c', 'builtins', 'harness_bits_bswap64'): 'VERIFY-235',
}
# The harnesses the signed-overflow analysis does not run, each with the
# record that measured it UNKNOWN there: contract.c's that end in the
# handler or abort(), "incomplete analysis" in about 2 s (VERIFY-240;
# VERIFY-241, the author's choice). Of util/'s, four UNKNOWN as fast, and
# file.c's four that stop at a type of the C library's it does not know
# (VERIFY-391; VERIFY-394).
OVERFLOW_UNDECIDED = {
    ('tools/cbmc/contract.c', 'hosted', 'harness_contract_default_handler'): 'VERIFY-240',
    ('tools/cbmc/contract.c', 'hosted', 'harness_contract_fail_'): 'VERIFY-240',
    ('tools/cbmc/contract.c', 'freestanding', 'harness_contract_fail_'): 'VERIFY-240',
    ('tools/cbmc/parse.c', 'default', 'harness_parse_i64'): 'VERIFY-394',
    ('tools/cbmc/parse.c', 'default', 'harness_parse_u64'): 'VERIFY-394',
    ('tools/cbmc/parse.c', 'default', 'harness_parse_f64'): 'VERIFY-394',
    ('tools/cbmc/parse.c', 'default', 'harness_parse_f32'): 'VERIFY-445',
    ('tools/cbmc/str_view.c', 'default', 'harness_str_trim_whitespace'): 'VERIFY-394',
    ('tools/cbmc/file.c', 'default', 'harness_file_error_from_errno_'): 'VERIFY-394',
    ('tools/cbmc/file.c', 'default', 'harness_file_read_all_arena'): 'VERIFY-394',
    ('tools/cbmc/file.c', 'default', 'harness_file_write_all'): 'VERIFY-394',
    ('tools/cbmc/file.c', 'default', 'harness_file_write_all_atomic'): 'VERIFY-394',
}
# The controls left out, each with the record that leaves it out: a
# control a path cannot refute here. None. lifetime.c's was, on plain
# (VERIFY-241, the author's choice): its claim was false for a counter
# CBMC's --nondet-static gives, and held from the counter's initializer,
# 1, where CPAchecker starts it. The claim it makes since VERIFY-384 is
# false from there too.
CONTROLS_OUT = {}
# The harnesses whose verdict is reported and holds nothing, each with the
# record that measures it: (unit, path, harness) -> record. bits.c's
# harness_bits_popcount, measured by VERIFY-230, is held TRUE since
# VERIFY-231.
MEASURED = {}
RECORDS = os.path.join(ROOT, 'docs', 'deviations.md')
PREPROCESS = ['gcc', '-E', '-P', '-std=c99', '-include', SHIM,
              '-I', os.path.join(ROOT, 'core', 'primitives'), '-I', os.path.join(ROOT, 'core'),
              '-I', ROOT]


# contract.h's static_require at C99, as gcc -E -P writes it: a structure whose
# bit-field has a negative width where the condition is false (VERIFY-385).
STATIC_REQUIRE = re.compile(r'struct (static_assert_\w+) \{ unsigned int holds_ : ([^;]*) \? 1 : -1; \};')


def rewrite(unit, source):
    """static_require in a unit's preprocessed source, as the array that it
    declared until VERIFY-385, which CPAchecker's parser has read in every run.
    Whether it reads a bit-field whose width is a conditional is not known, and
    one line that it refuses costs a unit every verdict. The condition is the
    same, and the compilers and CBMC check it."""
    with open(source, encoding='utf-8') as f:
        text = f.read()
    text, n = STATIC_REQUIRE.subn(r'typedef char \1[\2 ? 1 : -1];', text)
    if 'holds_' in text:
        fail(f'{unit}: a static_require that this script does not know how to read')
    if n:
        print(f'{unit}: {n} static_require read as an array', flush=True)
        with open(source, 'w', encoding='utf-8') as f:
            f.write(text)


def options(limit=LIMIT):
    return ['--64', '--timelimit', limit, '--heap', HEAP]


HARNESS = re.compile(r'^void (harness_\w+)\(void\)', re.M)
CONTROL = re.compile(r'^void (control_\w+)\(void\)', re.M)
VERDICT = re.compile(r'^Verification result: (TRUE|FALSE|UNKNOWN)\b.*$', re.M)
# A claim: the description a __CPROVER_assert gives, the text CPAchecker
# names through shim.h's __assert_fail where it finds the claim failed.
CLAIM = re.compile(r'__CPROVER_assert\([^;]*?,\s*"((?:[^"\\]|\\.)*)"\s*\)\s*;')
NAMED = re.compile(r'Condition "((?:[^"\\]|\\.)*)" failed')
# CBMC's primitives shim.h maps; any other an entry uses keeps it from
# CPAchecker (VERIFY-242).
PRIMITIVE = re.compile(r'\b__CPROVER_\w+')
SHIMMED = {'__CPROVER_assert', '__CPROVER_assume', '__CPROVER_isnanf', '__CPROVER_isnand', '__CPROVER_r_ok'}
# A step's budget, "--budget MINUTES": past it, no run starts, and the notice
# names those not run (VERIFY-242). None: no budget.
DEADLINE = None
# A function a unit defines: its name and its body.
DEFINITION = re.compile(r'^[A-Za-z_][\w \*]*?\b(\w+)\([^;{]*?\)\s*\n\{\n(.*?)^\}', re.M | re.S)
SHOWN = 1000             # characters of a verdict's line shown, at most
# Where a run gives no verdict, the first line that says why, if one does
# (VERIFY-241): CPAchecker's "Error: ..." or a Java exception's, and for an
# exception its first two frames, CPAchecker's own first frame and the
# first exception it says caused it (VERIFY-243).
ERROR = re.compile(r'^(Error:|Exception in thread|[\w.$]+(Exception|Error)\b)')
FRAME = re.compile(r'^at [\w.$/<>@-]+\(')
# CPAchecker's own warnings, shown where a control is not refuted where
# it should be (VERIFY-243): its log's lines of level WARNING or SEVERE.
WARNING = re.compile(r', (WARNING|SEVERE)\)$')
WARNINGS = 8             # of them shown, at most
# The signed-overflow check, measured (VERIFY-238), held (VERIFY-239):
# CPAchecker's own configuration for it, with its own specification, and a
# control appended to each preprocessed source, whose a + 1 overflows where
# a is INT_MAX, at the line OVERFLOW_AT is, which its FALSE must name.
OVERFLOW = ['--predicateAnalysis--overflow']
OVERFLOW_CONTROL = 'cpachecker_overflow_control'
OVERFLOW_AT = '    int b = a + 1;'
OVERFLOW_LINE = re.compile(r'integer overflow in line (\d+)\b')
OVERFLOW_CODE = '''
/* cpachecker.py's control for the signed-overflow check (VERIFY-238). */
extern int __VERIFIER_nondet_int(void);
void cpachecker_overflow_control(void)
{
    int a = __VERIFIER_nondet_int();
    int b = a + 1;
    (void)b;
}
'''


def fail(msg):
    print(f'cpachecker: {msg}', flush=True)
    print(f'::error title=cpachecker::{msg}', flush=True)
    sys.exit(1)


def launcher(tool):
    found = sorted(glob.glob(os.path.join(tool, '*', 'bin', 'cpachecker'))
                   + glob.glob(os.path.join(tool, '*', 'scripts', 'cpa.sh')))
    if not found:
        fail(f'no bin/cpachecker nor scripts/cpa.sh under {tool}')
    return found[0]


def java_env():
    """The environment CPAchecker runs in, its java, and where that is
    from: the runner's newest Temurin of JAVAS, else the java on PATH."""
    for v in JAVAS:
        home = os.environ.get(f'JAVA_HOME_{v}_X64', '')
        java = os.path.join(home, 'bin', 'java')
        if home and os.path.isfile(java):
            env = dict(os.environ, JAVA_HOME=home, JAVA=java)
            env['PATH'] = os.path.join(home, 'bin') + os.pathsep + env.get('PATH', '')
            return env, java, f'JAVA_HOME_{v}_X64'
    return dict(os.environ), 'java', 'the java on PATH'


def output_lines(cmd, env):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=env, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as e:
        return [f'{cmd[0]}: {e}']
    lines = [l.strip() for l in (r.stdout + r.stderr).splitlines()
             if l.strip() and not l.startswith('Picked up ')]
    return lines or [f'{cmd[0]}: no output, exit {r.returncode}']


def version_line(lines):
    """The line of `cpachecker --version` that names CPAchecker and a
    version, not the launcher's note on the heap (VERIFY-229's T4)."""
    for l in lines:
        if re.search(r'\bCPAchecker\b.*\d', l) and not l.startswith('Running CPAchecker'):
            return l
    return lines[0]


def why(lines):
    """Why a run gave no verdict: the first line that says, with an
    exception's frames (VERIFY-243), or else the last line."""
    found = [i for i, l in enumerate(lines) if ERROR.match(l)]
    if not found:
        return lines[-1] if lines else 'no output'
    i = found[0]
    frames, cause = [], []
    for l in lines[i + 1:]:
        if FRAME.match(l):
            frames.append(l)
        elif l.startswith('Caused by: ') and not cause:
            cause.append(l)
        elif not l.startswith('... '):
            break
    own = [f for f in frames if f.startswith('at org.sosy_lab.')][:1]
    shown = frames[:2] + [f for f in own if f not in frames[:2]] + cause
    return ' | '.join([lines[i]] + shown)


def run_one(tool, source, workdir, name, env, limit=LIMIT, config=()):
    """One entry function, under the default configuration or config:
    (verdict or None, its line or why it gave none, seconds, seconds of
    CPU, CPAchecker's warnings)."""
    os.makedirs(workdir, exist_ok=True)
    cmd = [tool, *config, *options(limit), '--entry-function', name, source]
    wall = WALL * int(limit.rstrip('s'))
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    start = time.time()
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=env,
                           cwd=workdir, timeout=wall)
        text = r.stdout + r.stderr
    except subprocess.TimeoutExpired as e:
        text = ''.join(x.decode('utf-8', 'replace') if isinstance(x, bytes) else (x or '')
                       for x in (e.stdout, e.stderr))
        text += f'\ncpachecker.py: stopped after {wall} s\n'
    seconds = round(time.time() - start, 1)
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu = round(after.ru_utime + after.ru_stime - before.ru_utime - before.ru_stime, 1)
    with open(os.path.join(workdir, 'log.txt'), 'w', encoding='utf-8') as f:
        f.write(' '.join(cmd) + '\n\n' + text)
    lines = [l.strip() for l in text.splitlines() if l.strip()]
    warnings = list(dict.fromkeys(l for l in lines if WARNING.search(l)))
    m = VERDICT.search(text)
    if m:
        return m.group(1), m.group(0).strip(), seconds, cpu, warnings
    return None, why(lines), seconds, cpu, warnings


def show_warnings(path, name, warnings, what=''):
    """A control's CPAchecker warnings, where it is not refuted where it
    should be (VERIFY-243)."""
    for w in warnings[:WARNINGS] or ['none']:
        print(f'{path} {name}{what}: CPAchecker\'s warning: {w[:300]}', flush=True)
    if len(warnings) > WARNINGS:
        print(f'{path} {name}{what}: and {len(warnings) - WARNINGS} more warnings', flush=True)


def entries(unit):
    """A unit's harnesses and its controls, by their names."""
    text = open(os.path.join(ROOT, unit), encoding='utf-8').read()
    return HARNESS.findall(text), CONTROL.findall(text)


def harnesses(n):
    """n harnesses, or 1 harness."""
    return f'{n} harness' + ('' if n == 1 else 'es')


def defined_in(source, names):
    """Those of names a preprocessed source defines, and those it does
    not."""
    text = open(source, encoding='utf-8').read()
    here = set(HARNESS.findall(text)) | set(CONTROL.findall(text))
    return [n for n in names if n in here], [n for n in names if n not in here]


def claims(unit, name):
    """An entry function's claims: the description of each __CPROVER_assert
    in its body, and in the body of each function of its unit it names,
    a handler it sets among them, as ptr.c's control sets contract_fails
    (VERIFY-240)."""
    text = open(os.path.join(ROOT, unit), encoding='utf-8').read()
    bodies = dict(DEFINITION.findall(text))
    body = bodies.get(name, '')
    return CLAIM.findall(body) + [c for f, b in bodies.items()
                                  if f != name and re.search(rf'\b{f}\b', body) for c in CLAIM.findall(b)]


def cbmc_only(unit, name):
    """The primitives of CBMC's own that an entry function uses, in its body
    or in a function of its unit it reaches, and shim.h does not map: an
    entry that uses one is not run (VERIFY-242)."""
    text = open(os.path.join(ROOT, unit), encoding='utf-8').read()
    bodies = dict(DEFINITION.findall(text))
    seen, todo, found = {name}, [name], set()
    while todo:
        body = bodies.get(todo.pop(), '')
        found |= set(PRIMITIVE.findall(body)) - SHIMMED
        for f in bodies:
            if f not in seen and re.search(rf'\b{f}\b', body):
                seen.add(f)
                todo.append(f)
    return sorted(found)


def listed(names, most=8):
    """names, the first most of them and how many more."""
    return ', '.join(names[:most]) + (f' and {len(names) - most} more' if len(names) > most else '')


def where(line, own):
    """Whether a FALSE's line puts it at its claim, one of own, which
    CPAchecker names, and the words: at its claim, and at each other
    condition it names; or at those others, not its claim."""
    named = list(dict.fromkeys(NAMED.findall(line)))
    others = [c for c in named if c not in own]
    if len(others) < len(named):
        return True, ' at its claim' + ''.join(f' and at "{c}"' for c in others)
    if others:
        return False, ', at ' + ' and at '.join(f'"{c}"' for c in others) + ', not its claim'
    return False, ', at no condition named'


def paths_of(unit):
    """The unit's paths, or the one --path names (VERIFY-245)."""
    paths = UNITS[unit]['paths']
    if ONLY_PATH is None:
        return list(paths.items())
    if ONLY_PATH not in paths:
        fail(f'--path {ONLY_PATH}: not a path of {unit}: {", ".join(paths)}')
    return [(ONLY_PATH, paths[ONLY_PATH])]


def prop(text):
    """A workflow command's property, escaped: GitHub ends a title at a
    comma or a colon (VERIFY-245)."""
    return (text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
            .replace(':', '%3A').replace(',', '%2C'))


def measured_by(unit, path):
    """The record that measures a unit's path, if one does: its entry's
    'measured', the record for every path, or for the paths it names."""
    m = UNITS[unit].get('measured')
    return m.get(path) if isinstance(m, dict) else m


def names_in(records, rid, name):
    """Whether the record rid names name, in backticks."""
    part = records.split(f'## {rid}:', 1)
    return len(part) == 2 and f'`{name}`' in part[1].split('\n## ', 1)[0]


def problems():
    """Each MEASURED, UNDECIDED, CLAIMS_UNDECIDED, SET_ASIDE,
    OVERFLOW_UNDECIDED or LIMITS entry not a path and a harness of a unit,
    or whose record does not name the harness; a harness in two tables
    that exclude each other; each unit measured whose record does not name
    it; an OVERFLOW_HELD entry on a path not measured; each ANALYZED_HELD,
    UNDECIDED_UNDER or SET_ASIDE_UNDER entry not of a unit held under an
    analysis ANALYZED names, or whose record does not name it
    (VERIFY-247)."""
    records = open(RECORDS, encoding='utf-8').read()
    out = []
    for table, entries_ in (('MEASURED', MEASURED), ('UNDECIDED', UNDECIDED),
                            ('CLAIMS_UNDECIDED', CLAIMS_UNDECIDED), ('SET_ASIDE', SET_ASIDE),
                            ('OVERFLOW_UNDECIDED', OVERFLOW_UNDECIDED),
                            ('LIMITS', {k: v[1] for k, v in LIMITS.items()})):
        for (unit, path, name), rid in sorted(entries_.items()):
            if unit not in UNITS or path not in UNITS[unit]['paths'] or name not in entries(unit)[0]:
                out.append(f'{table}: {unit} {path} {name} is not a unit, a path of it and a harness of it')
            if not names_in(records, rid, name):
                out.append(f'{table}: {path} {name}: {rid} does not name `{name}`')
    # A harness undecided in both checks is UNDECIDED's, not both of the
    # others' (VERIFY-243).
    for (a, ta), (b, tb) in (((MEASURED, 'MEASURED'), (UNDECIDED, 'UNDECIDED')),
                             ((MEASURED, 'MEASURED'), (SET_ASIDE, 'SET_ASIDE')),
                             ((SET_ASIDE, 'SET_ASIDE'), (UNDECIDED, 'UNDECIDED')),
                             ((LIMITS, 'LIMITS'), (UNDECIDED, 'UNDECIDED')),
                             ((CLAIMS_UNDECIDED, 'CLAIMS_UNDECIDED'), (UNDECIDED, 'UNDECIDED')),
                             ((CLAIMS_UNDECIDED, 'CLAIMS_UNDECIDED'), (MEASURED, 'MEASURED')),
                             ((CLAIMS_UNDECIDED, 'CLAIMS_UNDECIDED'), (SET_ASIDE, 'SET_ASIDE')),
                             ((CLAIMS_UNDECIDED, 'CLAIMS_UNDECIDED'), (LIMITS, 'LIMITS')),
                             ((CLAIMS_UNDECIDED, 'CLAIMS_UNDECIDED'), (OVERFLOW_UNDECIDED, 'OVERFLOW_UNDECIDED'))):
        for key in sorted(set(a) & set(b)):
            out.append(f'{key[1]} {key[2]}: both {ta} and {tb}')
    for (unit, path, name), rid in sorted(CONTROLS_OUT.items()):
        if unit not in UNITS or path not in UNITS[unit]['paths'] or name not in entries(unit)[1]:
            out.append(f'CONTROLS_OUT: {unit} {path} {name} is not a unit, a path of it and a control of it')
        if not names_in(records, rid, name):
            out.append(f'CONTROLS_OUT: {path} {name}: {rid} does not name `{name}`')
    for (unit, path), rid in sorted(OVERFLOW_HELD.items()):
        if unit not in UNITS or path not in UNITS[unit]['paths']:
            out.append(f'OVERFLOW_HELD: {unit} {path} is not a unit and a path of it')
        elif not measured_by(unit, path):
            out.append(f'OVERFLOW_HELD: {unit} {path} is not measured, its overflow check held anyway')
        elif not names_in(records, rid, unit):
            out.append(f'OVERFLOW_HELD: {unit} {path}: {rid}, which holds it, does not name `{unit}`')
    for (unit, analysis), rid in sorted(ANALYZED.items()):
        if unit not in UNITS or analysis not in ANALYSES:
            out.append(f'ANALYZED: {unit} {analysis} is not a unit and an analysis of ANALYSES')
        elif not names_in(records, rid, unit):
            out.append(f'ANALYZED: {unit} {analysis}: {rid}, which measures it, does not name `{unit}`')
    for (unit, analysis), rid in sorted(ANALYZED_HELD.items()):
        if (unit, analysis) not in ANALYZED:
            out.append(f'ANALYZED_HELD: {unit} {analysis} is not measured under that analysis: ANALYZED')
        elif not names_in(records, rid, unit):
            out.append(f'ANALYZED_HELD: {unit} {analysis}: {rid}, which holds it, does not name `{unit}`')
    for table, entries_ in (('UNDECIDED_UNDER', UNDECIDED_UNDER), ('SET_ASIDE_UNDER', SET_ASIDE_UNDER)):
        for (unit, path, name, analysis), rid in sorted(entries_.items()):
            if (unit, analysis) not in ANALYZED_HELD:
                out.append(f'{table}: {unit} {analysis} is not held under that analysis: ANALYZED_HELD')
            elif path not in UNITS[unit]['paths'] or name not in entries(unit)[0]:
                out.append(f'{table}: {unit} {path} {name} is not a path and a harness of it')
            if not names_in(records, rid, name):
                out.append(f'{table}: {path} {name}: {rid} does not name `{name}`')
    for key in sorted(set(UNDECIDED_UNDER) & set(SET_ASIDE_UNDER)):
        out.append(f'{key[1]} {key[2]} {key[3]}: both UNDECIDED_UNDER and SET_ASIDE_UNDER')
    for unit, entry in UNITS.items():
        m = entry.get('measured')
        for path in (m if isinstance(m, dict) else ()):
            if path not in entry['paths']:
                out.append(f'{unit}: measured {path} is not a path of it')
        for path in entry['paths']:
            rid = measured_by(unit, path)
            if rid and not names_in(records, rid, unit):
                out.append(f'{unit} {path}: {rid}, which measures it, does not name `{unit}`')
    return out


def check():
    out = problems()
    units = [f'{harnesses(len(entries(u)[0]))} of {u}' for u in UNITS]
    whole = sum(1 for u in UNITS for p in UNITS[u]['paths'] if measured_by(u, p))
    print(f'cpachecker check: {"; ".join(units)}; {len(MEASURED)} harness(es) and {whole} path(s) '
          f'measured; {len(UNDECIDED)} undecided; {len(CLAIMS_UNDECIDED)} left out of the claims check; '
          f'{len(SET_ASIDE)} set aside; {len(LIMITS)} with more time; '
          f'{len(OVERFLOW_UNDECIDED)} left out of the overflow check; {len(CONTROLS_OUT)} control(s) left out; '
          f'{len(ANALYZED)} unit(s) measured under another analysis too; {len(OVERFLOW_HELD)} path(s) whose '
          f'overflow check alone is held; {len(ANALYZED_HELD)} unit(s) held under another analysis, '
          f'{len(UNDECIDED_UNDER)} left out and {len(SET_ASIDE_UNDER)} set aside there; {len(out)} problem(s)')
    for p in out:
        print('  ' + p)
    return 1 if out else 0


def run(unit, tool_dir, report_only, analysis=None):
    """Each harness and control of each path of a unit under the default
    configuration, held or measured as the tables say; or, with analysis,
    under that configuration of ANALYSES, measured (VERIFY-244), or held
    where ANALYZED_HELD says (VERIFY-247)."""
    if unit not in UNITS:
        fail(f'{unit} is not a unit: {", ".join(UNITS)}')
    if analysis and (unit, analysis) not in ANALYZED:
        fail(f'{unit} is not measured under {analysis} analysis: {", ".join(f"{u} {a}" for u, a in ANALYZED)}')
    config = ANALYSES[analysis] if analysis else ()
    names, controls = entries(unit)
    tool = launcher(tool_dir)
    env, java, java_from = java_env()
    header = UNITS[unit]['header']
    lines = output_lines([tool, '--version', '--heap', HEAP], env)
    version = version_line(lines)
    jvm = output_lines([java, '-version'], env)[0]
    for l in lines[:10]:
        print(f'cpachecker --version: {l}', flush=True)
    print(f'Java: {jvm} ({java_from})', flush=True)
    print(f'its preprocessor: {output_lines(["gcc", "--version"], env)[0]}', flush=True)
    held_under = ANALYZED_HELD.get((unit, analysis)) if analysis else None
    if analysis:
        print(f'Options: {" ".join(options(LIMIT))} {" ".join(config)}, the default specification; '
              + (f'held ({held_under})' if held_under else f'measured ({ANALYZED[(unit, analysis)]})'),
              flush=True)
    else:
        print(f'Options: {" ".join(options(LIMIT))}, the default configuration and specification', flush=True)
        print(f'::notice title=cpachecker tool::{version}; Java: {jvm} ({java_from})', flush=True)
    stem = os.path.splitext(os.path.basename(unit))[0]
    short = UNITS[unit].get('title', os.path.basename(header))
    # Under another analysis, its title and its runs' directories say so;
    # the tables of the default configuration's verdicts do not apply.
    titled = f', {analysis} analysis' if analysis else ''
    tagged = f'-{analysis}' if analysis else ''
    bad = 0
    os.makedirs(OUT, exist_ok=True)

    def preprocessed(path, flags):
        source = os.path.abspath(os.path.join(OUT, f'{stem}-{path}.i'))
        r = subprocess.run([*PREPROCESS, *flags, os.path.join(ROOT, unit), '-o', source],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(f'gcc -E {unit} ({path}): {(r.stderr or r.stdout).strip()[:300]}')
        rewrite(unit, source)
        return source

    def run_entry(source, path, name):
        limit = LIMIT if analysis else LIMITS.get((unit, path, name), (LIMIT, None))[0]
        return limit, run_one(tool, source, os.path.abspath(os.path.join(OUT, f'{stem}-{path}{tagged}-{name}')),
                              name, env, limit, config)

    def left_out(path, name):
        """The record that leaves a harness out of this check, if one does."""
        if analysis:
            return UNDECIDED_UNDER.get((unit, path, name, analysis))
        return UNDECIDED.get((unit, path, name)) or CLAIMS_UNDECIDED.get((unit, path, name))

    def set_aside(path, name):
        """The record that sets a harness aside in this check, if one does."""
        if analysis:
            return SET_ASIDE_UNDER.get((unit, path, name, analysis))
        return SET_ASIDE.get((unit, path, name))

    # Every path's controls before any path's harnesses, so that a budget
    # spent on one path skips no other path's control (VERIFY-245).
    early = {}
    for path, flags in paths_of(unit):
        source = preprocessed(path, flags)
        for name in defined_in(source, controls)[0]:
            if (unit, path, name) in CONTROLS_OUT or cbmc_only(unit, name):
                continue
            early[(path, name)] = (None if DEADLINE and time.time() > DEADLINE
                                   else run_entry(source, path, name))
    for path, flags in paths_of(unit):
        source = preprocessed(path, flags)
        start, slowest, held, true, measured, controlled, aside = time.time(), None, 0, 0, [], [], []
        counts = {'TRUE': 0, 'FALSE': 0, 'UNKNOWN': 0, None: 0}
        # Under an analysis, measured but where ANALYZED_HELD holds it
        # (VERIFY-247).
        whole = ((None if held_under else ANALYZED[(unit, analysis)]) if analysis
                 else measured_by(unit, path))
        here, absent = defined_in(source, names)
        for name in absent:
            print(f'{path} {name}: not run, not in this path\'s source', flush=True)
        why_not = {n: left_out(path, n) for n in here}
        undecided = [n for n in here if why_not[n]]
        for name in undecided:
            print(f'{path} {name}: not run, undecided ({why_not[name]})', flush=True)
        run_controls = defined_in(source, controls)[0]
        for name in [c for c in run_controls if (unit, path, c) in CONTROLS_OUT]:
            print(f'{path} {name}: not run, left out ({CONTROLS_OUT[(unit, path, name)]})', flush=True)
            controlled.append(f'left out ({CONTROLS_OUT[(unit, path, name)]})')
        run_controls = [c for c in run_controls if (unit, path, c) not in CONTROLS_OUT]
        primitives = {n: cbmc_only(unit, n) for n in here + run_controls}
        foreign = [n for n in here + run_controls if primitives[n]]
        for name in foreign:
            print(f'{path} {name}: not run, CBMC\'s own primitives: {", ".join(primitives[name])}', flush=True)
        spent = []
        # The controls first, run before any path's harnesses (VERIFY-244,
        # VERIFY-245); their time counts in their path's minutes.
        start -= sum(r[1][2] for (p, _), r in early.items() if p == path and r)
        for name in run_controls + [n for n in here if n not in undecided]:
            if name in foreign:
                continue
            if name in controls:
                result = early.get((path, name))
            elif DEADLINE and time.time() > DEADLINE:
                result = None
            else:
                result = run_entry(source, path, name)
            if result is None:
                if name in controls:
                    controlled.append('not run, the budget spent')
                else:
                    spent.append(name)
                print(f'{path} {name}: not run, the budget spent', flush=True)
                # A held run the budget skips fails the step (VERIFY-243).
                if not whole and not report_only and (analysis or (unit, path, name) not in MEASURED):
                    bad += 1
                    held_as = ('FALSE at its claim' if name in controls or set_aside(path, name)
                               else 'TRUE')
                    print(f'::error title={prop(f"cpachecker {short} {path}{titled}")}::{name}: not run, the '
                          f'budget spent, where {held_as} is held', flush=True)
                continue
            limit, (verdict, line, seconds, cpu, warnings) = result
            shown = verdict or 'no verdict'
            at_claim, at = where(line, claims(unit, name)) if verdict == 'FALSE' else (False, '')
            state = shown + at
            of = f' of its {limit.rstrip("s")} s' if limit != LIMIT else ''
            print(f'{path} {name}: {shown}, {seconds} s, {cpu} s of CPU{of}; {line[:SHOWN]}', flush=True)
            if name in controls and not at_claim:
                show_warnings(path, name, warnings)
            if slowest is None or seconds > slowest[1]:
                slowest = (name, seconds, cpu, of)
            rid = set_aside(path, name)
            if name in controls:
                controlled.append(state)
                wrong = not at_claim
            else:
                counts[verdict] += 1
                if whole:
                    wrong = False
                elif not analysis and (unit, path, name) in MEASURED:
                    measured.append(f'{name} {shown}, {seconds} s, {cpu} s of CPU')
                    wrong = False
                elif rid:
                    aside.append((name, state, rid))
                    wrong = not at_claim
                else:
                    held += 1
                    true += verdict == 'TRUE'
                    wrong = verdict != 'TRUE'
            if wrong and not report_only and not whole:
                bad += 1
                held_as = (f'FALSE at its claim is held, CPAchecker\'s false report set aside ({rid})'
                           f'{", the entry stale" if verdict == "TRUE" else ""}' if rid and name not in controls
                           else 'FALSE at its claim is held' if name in controls else 'TRUE is held')
                print(f'::error title={prop(f"cpachecker {short} {path}{titled}")}::{name}: {state}, where '
                      f'{held_as}: {line[:SHOWN]}', flush=True)
        left = (f'{len(absent)} not in this path\'s source: {", ".join(absent)}; ' if absent else '')
        left += (f'{len(undecided)} undecided, not run '
                 f'({", ".join(sorted({why_not[n] for n in undecided}))}): {", ".join(undecided)}; '
                 if undecided else '')
        left += (f'{len(foreign)} not run, CBMC\'s own primitives: {listed(foreign)}; ' if foreign else '')
        left += (f'{len(spent)} not run, the budget spent: {listed(spent)}; ' if spent else '')
        kept = ''
        if aside:
            states = sorted({s for _, s, _ in aside})
            kept = (f'{len(aside)} set aside, CPAchecker\'s false reports '
                    f'({", ".join(sorted({r for _, _, r in aside}))})'
                    + (f', each {states[0]}: {", ".join(n for n, _, _ in aside)}; ' if len(states) == 1
                       else f': {", ".join(f"{n} {s}" for n, s, _ in aside)}; '))
        slow = (f'the slowest {slowest[0]}, {slowest[1]} s, {slowest[2]} s of CPU{slowest[3]}' if slowest
                else 'none run')
        tail = (f'{left}{kept}the control {", ".join(controlled) or "absent"}; {slow}; '
                f'{(time.time() - start) / 60:.1f} minutes')
        if not here and not run_controls:
            summary = f'cpachecker {short} {path}{titled}: no harness'
        elif whole:
            ran = len([n for n in here if n not in undecided and n not in foreign and n not in spent])
            summary = (f'cpachecker {short} {path}{titled}: measured, not held ({whole}): {harnesses(ran)}, '
                       f'{counts["TRUE"]} TRUE, {counts["UNKNOWN"]} UNKNOWN, {counts["FALSE"]} FALSE, '
                       f'{counts[None]} without a verdict; {tail}')
        else:
            summary = (f'cpachecker {short} {path}{titled}: {true} of {held} held harnesses TRUE; measured, '
                       f'not held: {"; ".join(measured) or "none"}; {tail}')
        print(summary, flush=True)
        print(f'::notice title={prop(f"cpachecker {short} {path}{titled}")}::{summary}', flush=True)
    if report_only:
        print('report only: the verdicts hold nothing', flush=True)
        return 0
    return 1 if bad else 0


def overflow(unit, tool_dir):
    """Each harness of each path of a unit, but those UNDECIDED names, and
    the overflow control, under CPAchecker's signed-overflow analysis: each
    harness held TRUE, and the control FALSE at its line (VERIFY-239)."""
    if unit not in UNITS:
        fail(f'{unit} is not a unit: {", ".join(UNITS)}')
    names = entries(unit)[0]
    tool = launcher(tool_dir)
    env = java_env()[0]
    print(f'Options: {" ".join(OVERFLOW + options(LIMIT))}, the configuration\'s own specification', flush=True)
    stem = os.path.splitext(os.path.basename(unit))[0]
    short = UNITS[unit].get('title', os.path.basename(UNITS[unit]['header']))
    os.makedirs(OUT, exist_ok=True)
    failed = 0
    for path, flags in paths_of(unit):
        source = os.path.abspath(os.path.join(OUT, f'{stem}-{path}-overflow.i'))
        r = subprocess.run([*PREPROCESS, *flags, os.path.join(ROOT, unit), '-o', source],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(f'gcc -E {unit} ({path}): {(r.stderr or r.stdout).strip()[:300]}')
        rewrite(unit, source)
        here, absent = defined_in(source, names)
        with open(source, encoding='utf-8') as f:
            before = f.read().count('\n')
        with open(source, 'a', encoding='utf-8') as f:
            f.write(OVERFLOW_CODE)
        its_line = str(before + 1 + OVERFLOW_CODE.split('\n').index(OVERFLOW_AT))
        start, slowest, control, true, bad = time.time(), None, 'absent', 0, 0
        counts = {'TRUE': 0, 'FALSE': 0, 'UNKNOWN': 0, None: 0}
        # Held where OVERFLOW_HELD says, though the path is measured
        # (VERIFY-245).
        whole = None if (unit, path) in OVERFLOW_HELD else measured_by(unit, path)
        for name in absent:
            print(f'{path} {name}, signed overflow: not run, not in this path\'s source', flush=True)
        why = {n: UNDECIDED.get((unit, path, n)) or OVERFLOW_UNDECIDED.get((unit, path, n)) for n in here}
        undecided = [n for n in here if why[n]]
        for name in undecided:
            print(f'{path} {name}, signed overflow: not run, undecided ({why[name]})', flush=True)
        primitives = {n: cbmc_only(unit, n) for n in here}
        foreign = [n for n in here if primitives[n] and n not in undecided]
        for name in foreign:
            print(f'{path} {name}, signed overflow: not run, CBMC\'s own primitives: '
                  f'{", ".join(primitives[name])}', flush=True)
        spent = []
        for name in [n for n in here if n not in undecided and n not in foreign] + [OVERFLOW_CONTROL]:
            if DEADLINE and time.time() > DEADLINE and name != OVERFLOW_CONTROL:
                spent.append(name)
                print(f'{path} {name}, signed overflow: not run, the budget spent', flush=True)
                # A held run the budget skips fails the step (VERIFY-243).
                if not whole:
                    bad += 1
                    print(f'::error title=cpachecker {short} {path} overflow::{name}: not run, the budget '
                          f'spent, where TRUE is held', flush=True)
                continue
            verdict, line, seconds, cpu, warnings = run_one(
                tool, source, os.path.abspath(os.path.join(OUT, f'{stem}-{path}-overflow-{name}')),
                name, env, LIMIT, OVERFLOW)
            shown = verdict or 'no verdict'
            print(f'{path} {name}, signed overflow: {shown}, {seconds} s, {cpu} s of CPU; {line[:SHOWN]}',
                  flush=True)
            if slowest is None or seconds > slowest[1]:
                slowest = (name, seconds, cpu)
            if name == OVERFLOW_CONTROL:
                named = list(dict.fromkeys(OVERFLOW_LINE.findall(line)))
                at_line = verdict == 'FALSE' and its_line in named
                control = shown + ('' if verdict != 'FALSE' else ' at its line' if at_line else
                                   f', at line {", ".join(named)}, not its line' if named else ', at no line named')
                wrong, state, held_as = not at_line, control, 'FALSE at its line'
                if not at_line:
                    show_warnings(path, name, warnings, ', signed overflow')
            else:
                counts[verdict] += 1
                true += verdict == 'TRUE'
                wrong, state, held_as = verdict != 'TRUE', shown, 'TRUE'
            if wrong and not whole:
                bad += 1
                print(f'::error title=cpachecker {short} {path} overflow::{name}: {state}, where {held_as} '
                      f'is held: {line[:SHOWN]}', flush=True)
        failed += bad
        left = (f'{len(absent)} not in this path\'s source: {", ".join(absent)}; ' if absent else '')
        left += (f'{len(undecided)} undecided, not run '
                 f'({", ".join(sorted({why[n] for n in undecided}))}): {", ".join(undecided)}; '
                 if undecided else '')
        left += (f'{len(foreign)} not run, CBMC\'s own primitives: {listed(foreign)}; ' if foreign else '')
        left += (f'{len(spent)} not run, the budget spent: {listed(spent)}; ' if spent else '')
        ran = len(here) - len(undecided) - len(foreign) - len(spent)
        tail = (f'{left}the control {control}; the slowest {slowest[0]}, {slowest[1]} s, {slowest[2]} s of CPU; '
                f'{(time.time() - start) / 60:.1f} minutes')
        if whole:
            summary = (f'cpachecker {short} {path}, signed overflow: measured, not held ({whole}): '
                       f'{harnesses(ran)}, {counts["TRUE"]} TRUE, {counts["UNKNOWN"]} UNKNOWN, '
                       f'{counts["FALSE"]} FALSE, {counts[None]} without a verdict; {tail}')
        else:
            summary = (f'cpachecker {short} {path}, signed overflow: {true} of {ran} '
                       f'held harnesses TRUE; {tail}')
        print(summary, flush=True)
        print(f'::notice title=cpachecker {short} {path} overflow::{summary}', flush=True)
    return 1 if failed else 0


def main(argv):
    # "--limit SECONDS": a measurement's own limit, each run's CPU time; what is
    # held has SV-COMP's (VERIFY-434).
    global LIMIT
    if '--limit' in argv:
        i = argv.index('--limit')
        LIMIT = f'{int(argv[i + 1])}s'
        argv = argv[:i] + argv[i + 2:]
    global DEADLINE
    if '--budget' in argv:
        i = argv.index('--budget')
        DEADLINE = time.time() + 60 * float(argv[i + 1])
        argv = argv[:i] + argv[i + 2:]
    global ONLY_PATH
    if '--path' in argv:
        i = argv.index('--path')
        ONLY_PATH = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    analysis = None
    if '--analysis' in argv:
        i = argv.index('--analysis')
        analysis = argv[i + 1]
        if analysis not in ANALYSES:
            fail(f'--analysis {analysis}: not one of {", ".join(ANALYSES)}')
        argv = argv[:i] + argv[i + 2:]
    if len(argv) >= 5 and argv[1] == 'run' and argv[3] == '--tool':
        return run(argv[2], argv[4], '--report-only' in argv[5:], analysis)
    if len(argv) == 5 and argv[1] == 'overflow' and argv[3] == '--tool':
        return overflow(argv[2], argv[4])
    if len(argv) == 2 and argv[1] == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
