# Verification Record

## Overview

This document records the formal verification status of Canon-C library
headers. Verification is performed using Frama-C WP (Weakest Precondition)
with ACSL contracts, enforced in CI on every push to master that can
change it.

Combined verification status across all annotated headers:

| Metric               | Value                                                                          |
|----------------------|--------------------------------------------------------------------------------|
| **Headers verified** | 26 (checked.h, saturating.h, bits.h, compare.h, ptr.h, slice.h, memory.h, arena.h, pool.h, region.h, error.h, option, result, borrow.h, diag.h, vec, deque, bitset, priority_queue.h, range.h, stringbuf.h, vec_range.h, vec_fmt.h, stack.h, array.h, hashmap) — lifetime.h is a 27th unit of narrower scope, see VERIFY-021; and `algo/`'s nine modules are proved in families of `7`, counted apart (the roadmap's "algo/", at the end) |
| **Functions**        | 533 annotated and verified: those of `docs/traceability.md`'s proof table, but lifetime.h's 1, counted separately |
| **Total obligations**| 66028 (summed over the 26 verification units and the order of compare.h's comparators; substrate goals are re-emitted in each downstream unit, so this counts goal-instances, not distinct obligations) |
| **Proved automatic** | 65387 (99.03%)                                                                 |
| **Unproved**         | 641 (each filed by name in `docs/deviations.md`; see per-header sections)      |

*Recomputed 2027-01-01 (VERIFY-427, as VERIFY-424's probe measured).* The priority queue says which element is in front. The
order of its elements is stated and kept by each call, for any comparator that
is an order, and each value is there as many times as before, but for the one
that comes or goes. +198 obligations, +198 proved, +0 unproved. The card
previously read 26 / 533 / 65599 / 64958 / 641.

*Recomputed 2027-01-01 (VERIFY-428, as VERIFY-426's probe measured).* mem_swap takes two regions of any size, a large one by a loop
of its own, and the priority queue has one way to swap where it had two.
+231 obligations, +231 proved, +0 unproved. The card
previously read 26 / 533 / 65797 / 65156 / 641.

*Recomputed 2026-12-31 (VERIFY-422, as VERIFY-417's probe measured).* `bitset_and`,
`bitset_or` and `bitset_xor` say which bits they leave, and
`bitset_clear_padding` that it leaves every bit below the capacity: +36
obligations, +35 proved, and one unproved, the mask of ones that CBMC checks. The card
previously read 26 / 533 / 65563 / 64923 / 640.

*Recomputed 2026-12-31 (VERIFY-421, as VERIFY-412's push gave it).* Two
rows are brought to what `6` printed. `array.h` states the four clauses that
VERIFY-413 gave `slice.h`, of its own slices: six obligations more, each proved.
The hash map has thirteen fewer, for some of its goals stood in two of the
probe's cases and had been counted twice; and one goal of `bits.h`'s, proved in
its own unit, finds no prover among the hash map's lemmas. The card
previously read 26 / 533 / 65570 / 64931 / 639.

*Recomputed 2026-12-31 (VERIFY-414, as VERIFY-410's probe measured).* The hash map says which element a call finds. Its slots have
an order, stated since VERIFY-414 and kept by each call, and from it follows
that `get` gives what `insert` stored. Its search is one function where it was
written four times, and so are the way in and the way out. -409 obligations,
-408 proved, -1 unproved: the mask that wraps an index is a comparison now,
which WP proves. The card
previously read 26 / 528 / 65979 / 65339 / 640.

*Recomputed 2026-12-31 (VERIFY-413, as VERIFY-408's probe measured).* Nine headers say more of a call that works, for the caller
that goes on with what it gave: which bytes and bits it leaves, where a block
lies and that it may be written, how long a view is, which element is in front.
+1087 obligations, +1087 proved. The card
previously read 26 / 528 / 64892 / 64252 / 640.

*Recomputed 2026-12-31 (VERIFY-407, as VERIFY-405's probe measured).* A container's calls that may be refused say what a refusal
leaves, as a result, which a caller's proof can use: the length and the
elements, or how many are in use, are what they were. +842 obligations, +842
proved. The card
previously read 26 / 528 / 64050 / 63410 / 640.

*Recomputed 2026-12-31 (VERIFY-400, as VERIFY-397's probe measured).* `slice.h` has five functions more, a
read-only byte view's own; `bytes_take`, `str_take` and `str_from_cstr` say how
long what they give is; and `borrowed_str_eq` says when it is true. 121 goals
more in each of the fifteen units that include `slice.h`, and one more in the
four that include `borrow.h`, each proved. +1819 obligations, +1819 proved. The card
previously read 26 / 523 / 62231 / 61591 / 640.

*Recomputed 2026-12-31 (VERIFY-399, as VERIFY-397's probe measured).* `checked.h` has five functions more, at
`i64`; its three at `isize` ask one comparison for each sign, where they asked
for a cascade of cases; and `checked_add` and `checked_add_u64` ask whether the
sum fits, where they asked whether it had wrapped. Each unit that includes the
header, seventeen, has 987 goals fewer and 985 proved fewer: the two that
VERIFY-002 argued by hand are proved, in each of them. -16779 obligations, -16745
proved, -34 unproved. The card
previously read 26 / 518 / 79010 / 78336 / 674.

*Recomputed 2026-12-30 (VERIFY-396, as VERIFY-392's probe measured).* The
comparisons say what true means, that the bytes are the same, and the string
buffer's appends which characters they add: 20 goals more in slice.h's unit,
38 in memory.h's, 67 in stringbuf.h's, and as many in each unit that includes
them, fifteen in all, each proved. +556 obligations, +556 proved. The card
previously read 26 / 518 / 78454 / 77780 / 674.

*Recomputed 2026-12-30 (VERIFY-394, as VERIFY-387's probe measured).* One goal
of region.h's is proved, `region_end`'s loop variant, 3735 / 3772 to 3736 / 3772:
WP is asked for it where the contract claims that the call ends. +1 proved, -1
unproved. The card previously read 26 / 518 / 78454 / 77779 / 675.

*Recomputed 2026-12-30 (VERIFY-390, the pins it predicts).* `mem_move`'s
contract says that the bytes it leaves are the source's as they were, as
`mem_copy`'s does: 4 goals more in memory.h's unit, 2868 / 2899 to 2872 /
2903, and in each of the ten units that include it, all proved. +44
obligations, +44 proved, no unproved goal added or closed. The card
previously read 26 / 518 / 78410 / 77735 / 675.

*Recomputed 2026-12-29 (VERIFY-386, the pins of what VERIFY-385's push
measured).* Four units move. pool.h, 4084 / 4118 to 4054 / 4087: its resets
allocate no more, and `pool_init`'s division bound is proved, so that no goal
of its own is open. region.h, 3717 / 3756 to 3731 / 3768: a hook leaves the
list before it is called, and the two stores after the call are gone. diag.h,
3077 to 3090, and bitset, 4998 / 5072 to 5021 / 5095, their new clauses proved.
+17 obligations, +20 proved, 3 fewer unproved. The card previously read
26 / 518 / 78393 / 77715 / 678.

*Recounted 2026-12-29 (VERIFY-381): no pin moved.* The card was 4 goals short:
VERIFY-196's pin of diag.h, 3073 to 3077, had not been added to it. And it
counted 24 functions too many. compare.h's were counted as 28 and arena.h's as
25: they are 24, and 22 in the build that WP reads. Of priority_queue.h's 41,
the 17 that its macro makes are not this unit's: the `-CC` family `pq` proves
them. +4 obligations, +4 proved. The card previously read 26 / 542 / 78389 /
77711 / 678. Since this record `8 · Records` compares this card, the roadmap
below and the other pages' tables with the pins, at each push
(`tools/doc_tables.py`).

*Recomputed 2026-12-27 (VERIFY-376, the pins it predicts).* `mem_copy`'s
contract says that the copy holds the source's bytes, and `mem_swap`'s that
the two regions hold each other's: 12 goals more in memory.h's unit, 2856 /
2887 to 2868 / 2899, and in each of the ten units that include it, all
proved. +132 obligations, +132 proved, no unproved goal added or closed. The
card previously read 26 / 542 / 78257 / 77579 / 678.

*Recomputed 2026-12-25 (VERIFY-365, the pins it predicts).* The contracts of
compare.h's four comparators at `f32` and `f64` state each result exactly, 20
goals more in compare.h's unit, 248 / 248 to 268 / 268, and in
priority_queue.h's, 4722 / 4760 to 4742 / 4780, all proved. +40 obligations,
+40 proved, no unproved goal added or closed. The card previously read
26 / 542 / 78217 / 77539 / 678.

*Recomputed 2026-12-25 (VERIFY-362 and VERIFY-363, the pins they predict).*
compare.h's 20 contracts at integer types state each result exactly, 40 goals
more in compare.h's unit, 208 / 208 to 248 / 248, and in priority_queue.h's,
which includes it, 4682 / 4720 to 4722 / 4760. `pool_init`'s contract says
that a call that fails leaves the pool as it was, 5 goals more in pool.h's,
4067 / 4101 to 4072 / 4106. Each is proved (VERIFY-360 measured them in a
copy). +85 obligations, +85 proved, no unproved goal added or closed. The
card previously read 26 / 542 / 78132 / 77454 / 678.

*Recomputed 2026-12-25 (VERIFY-356, the pins it predicts).*
`hashmap_insert` gives a key the map has its new value where the map is at
its load limit too: it looks the key up with `hashmap_get_or_null`, now
defined before it. One path more to its return, a call with two
preconditions and a write to a slot's value: 26 goals more, counted by a
probe before the change (VERIFY-354), all proved. One unit moves, hashmap,
4735 / 4777 to 4761 / 4803, its 42 unproved the same names. The card
previously read 26 / 542 / 78106 / 77428 / 678.

*Recomputed 2026-12-05 (VERIFY-187, the pins it predicts); saturating.h's
unit, 963 goals, all proved, added by VERIFY-316.* Each of
hashmap's two probe loops counts its frame at the function's entry,
`map->slots[0 .. \at(map->capacity, Pre) - 1]`: WP read the count in the
memory its own havoc produces, over a region that count spans, and could
not compare it with the frame's (VERIFY-184). The four frame goals of
`insert` and `remove` are proved, by Qed, and no goal is added
(VERIFY-185). One unit moves, hashmap, 4731 / 4777 to 4735 / 4777, its
unproved 46 to 42. +4 proved, -4 unproved. The card previously read 25 /
512 / 77143 / 76461 / 682.

*Recomputed 2026-12-03 (VERIFY-176, the pin VERIFY-175's run measured).*
`hashmap_insert`'s `is_new_key`, assigned `true` and never changed, is
removed (VERIFY-175): `len` grows whenever the probe reaches an empty
slot. Its test was a branch on the way to that return, so under
`-wp-split` each goal past it had a part for each side: the six
postconditions; two of the frame's checks, the call's result and the
return value; and the default `exits \false`, checked at the two calls
after it. The nine parts on the false side, which `is_new_key = 1`
contradicts, go with it, each proved before. One unit moves, hashmap,
4740 / 4786 to 4731 / 4777, its 46 unproved the same names. −9
obligations, −9 proved; VERIFY-175 predicted eight, the exits clause's
part not in its count. The card previously read 25 / 512 / 77152 /
76470 / 682.

*Recomputed 2026-12-03 (VERIFY-173, the pins it predicts).* `error.h`
gains a code, `ERR_EMPTY`, and `error_message` a case for it: one path
more to its return, on which its postcondition and its frame each gain a
part, both proved (VERIFY-034's rule: under `-wp-split`, a part per path).
Each unit whose closure includes `error.h` proves `error_message` again,
and nine units move, +2 each: error.h 67 / 67, diag.h 3073 / 3073, vec
5505 / 5598, deque 1655 / 1667, priority_queue.h 4682 / 4720, vec_range.h
5185 / 5230, vec_fmt.h 5261 / 5308, stack.h 5744 / 5813 and hashmap
4740 / 4786; -CC's vec, deque and vec_struct move as their units do. +18
obligations, +18 proved, no unproved goal added or closed. The card
previously read 25 / 512 / 77134 / 76452 / 682.

*Recomputed 2026-11-18 (VERIFY-087 run 2, enforced from its run 3).*
Two units move: array.h from 2863 / 2887 to 2856 / 2878, and diag.h
from 3073 / 3074 to 3071 / 3071. `array_<T>_<N>_zero`,
`array_<T>_<N>_from_ptr` and `diag_init` store values of their types
where they called `memset` on a local object, and `from_ptr` copies
element by element where it called `memcpy`. The three `memset`
preconditions were the goals left unproved: false in WP's typed model,
which counts an object in cells of its type, not in bytes, and taken as
hypotheses past the calls, they made what WP proved there of nothing
(VERIFY-087 run 1, WP's smoke tests; "Past `memcmp`'s call", below).
The change takes away 12 obligations, 9 proved and 3 unproved: the
copy's loop has fewer goals than the calls it replaces. The card
previously read 25 / 512 / 77146 / 76461 / 685.

*Corrected 2026-11-16 (VERIFY-084's close).* VERIFY-079's run 2
(14782ad) moved vec_range.h from 5179 / 5224 to 5183 / 5228, the four
parts of its assertion `kept`, all proved, and left the card; the
recomputation below added to the card as it stood. +4 obligations, +4
proved. The card is again the sum of the units' pinned lines, which
`13 · Prover agreement` #15 totals: 77150 / 76465 with lifetime.h's
4 / 4. The card previously read 25 / 512 / 77142 / 76457 / 685.

*Recomputed 2026-11-16 (VERIFY-084 run 2).* A unit of its own proves
that each of compare.h's 24 comparators is a total order:
`frama-c-compare-order`, 3156 / 3156 ("compare.h's comparators as total
orders", below). +3156 obligations, +3156 proved, no unproved goal. Its 72
functions are a driver's, not the library's, so the functions row does not
count them. The card previously read 25 / 512 / 73986 / 73301 / 685.

*Recomputed 2026-11-13 (VERIFY-073 run 2).* One unit moves, diag.h, from
3050 / 3058 to 3073 / 3074: diag_push's shift of a full chain is a loop of
frame copies, not a memmove, and its contract states the earlier frames
kept whole. +16 obligations, +23 proved, 7 unproved fewer: the memmove's,
gone or proved, as VERIFY-073's probe measured (run 1c). The card
previously read 25 / 512 / 73970 / 73278 / 692.

*Recomputed 2026-11-08 (VERIFY-062 phase A, enforced from its run 4).*
vec's and deque's contracts now say that a container's pointer is NULL
exactly when its capacity is 0, and `vec_init(buffer, 0)` gives NULL. Two
units move, +8 each, every added goal proved, no unproved goal added or
closed: vec 5503 / 5596 and stack.h 5742 / 5811; -CC's vec and vec_struct
move as vec does. deque, vec_range.h and vec_fmt.h's contracts change with
no goal added. Runs 2 and 3 (ba39dea, 12ee338) gave the same lines and
names; run 1 (366832e), with vec_init's conditional expression, counted 4
more in each. The pointer probe closes 19 of its names: 1016 / 1073
(`9 · Probes` #8 and #9). The card previously read 25 / 512 / 73954 /
73262 / 692.

*Not recomputed 2026-11-07 (VERIFY-061): no pin moved.* The card counts
what the automatic provers prove. Coq proves bits.h's twelve residual
goals, as WP states them, at x86_64 and the nine machine models of
VERIFY-060 (`12 · Coq: bits.h`, enforced), so bits.h's goals are proved
757 / 757 ("core/primitives/bits.h", below). The twelve's copies in other
units stay among the 692: `frama-c-bitset` and `frama-c-hashmap` pin them
under WP's Typed+Cast model, which these proofs do not cover. Since
VERIFY-061, `frama-c-bits` names its twelve, not the sample of six that
the VERIFY-039 note below describes.

*Not recomputed 2026-11-06 (VERIFY-060): no pin moved.* The card counts
each unit at x86_64. VERIFY-060 proves the ten core/ units at nine more
machine models, each job enforced on its own pins: 90 jobs, and at no model
an unproved goal that x86_64 proves ("Machine models", below).

*Recomputed 2026-11-05 (VERIFY-059, enforced from its run 3).* ptr.h's
`ptr_in_range` and `ptr_range_in_range` now compare addresses as
`uintptr_t` values, and each contract states its result for non-null
arguments; the second had returned true for a range starting past the
region's end, a result its contract left unstated. Every unit that
includes ptr.h proves the two results: +144 obligations and +144 proved
over twelve units, +12 each, no unproved goal added or closed. Per unit:
ptr.h 1966 / 1972, memory.h 2856 / 2887, arena.h 3537 / 3570, pool.h
4067 / 4101, region.h 3705 / 3744, vec 5495 / 5588, bitset 4986 / 5060,
priority_queue.h 4680 / 4718, vec_range.h 5179 / 5224, vec_fmt.h
5259 / 5306, stringbuf.h 4809 / 4846, stack.h 5734 / 5803;
`frama-c-arena-32`, `frama-c-win64`'s memory and -CC's vec and vec_struct
move as their units do. Runs 1 and 2 (afabc7d, db4509d) gave the same lines
and names, and the pointer probe was unchanged (`9 · Probes` #5:
987 / 1073). The card previously read 25 / 512 / 73810 / 73118 / 692.

*Recomputed 2026-11-04 (VERIFY-058, enforced from its run 3).* ptr.h's
`ptr_offset`, `ptr_offset_const` and `ptr_retreat` now require, as
`in_object`, that their result stay in its object (C11 6.5.6p8), and
`ptr_elem` and `ptr_elem_const`, which call them, the same of
`base + index * elem_size`. Every call in a verified unit owes the clause
and proves it: +104 obligations and +104 proved over twelve units, no
unproved goal added or closed. Per unit: ptr.h +2 (1954 / 1960), memory.h
+2 (2844 / 2875), bitset +2 (4974 / 5048), arena.h, region.h, vec,
vec_range.h, vec_fmt.h, stringbuf.h and stack.h +8 each (3525 / 3558,
3693 / 3732, 5483 / 5576, 5167 / 5212, 5247 / 5294, 4797 / 4834,
5722 / 5791), pool.h +19 (4055 / 4089) and priority_queue.h +23
(4668 / 4706); `frama-c-arena-32` and -CC's vec and vec_struct move as their
units do. Runs 1 and 2 (a32639e, 6102084) gave the same lines and names. With
`-warn-invalid-pointer`, the three goals VERIFY-057 found false are now
proved in all twelve units (`9 · Probes` #4: 987 / 1073). The card
previously read 25 / 512 / 73706 / 73014 / 692.

*Not recomputed 2026-11-04 (VERIFY-057): no pin moved.* "Absence of
runtime errors" in the sections below means what `-wp-rte` checks under the
proof jobs' options. Those do not include the pointers a unit computes or
reads, which C leaves undefined outside their object (C11 6.5.6p8) or after
it ends (6.2.4p2); Frama-C checks them only under `-warn-invalid-pointer`,
which no proof job sets. A probe ran every unit with it once, report-only
(`9 · Probes` #3 on 9207897): 1073 such goals in 21 units, 951 proved and
122 unproved, 44 names. Three are false: ptr.h's `ptr_offset`,
`ptr_offset_const` and `ptr_retreat` admit a result outside its object, and
VERIFY-058 is their repair. The other 41 are read by kind in VERIFY-057's
score: the alignment helpers' integer-to-pointer conversion, stored pointers
the contracts leave free, `\valid_function`, which WP 29 does not implement,
and three true but unproved.

*Recomputed 2026-11-03 (VERIFY-056, hashmap enforced from its run 3).*
`frama-c-hashmap`'s pin moves from 4585 / 4640 to 4738 / 4784: +144
obligations, +153 proved and -9 unproved. `remove`'s fix and `insert`'s
loop invariant closed nine of its own goals and added 144 more, all proved;
one goal kept its meaning under a new part number. Its six own residuals
are the two masks and four frame goals, each filed by name. Runs 1 and 2
(8152928, 2bad3cd) gave the same line and names. The card previously read
25 / 512 / 73562 / 72861 / 701.

*Not recomputed 2026-11-03 (the docs sweep): no pin moved.* hashmap's
`remove` is defective at capacities 1 and 2, found after its unit was
enforced. Six of its 55 unproved goals are false for a call the contracts
admit, not true as filed (VERIFY-055, "Correction (2026-11-03)");
VERIFY-056 is the repair. The figures above are the pins, which count what
WP proves. bitset.h's, priority_queue.h's and stringbuf.h's sections are
brought to the VERIFY-008 overlap fix's pins, which their notes had missed.

*Recomputed 2026-11-03 (VERIFY-055, hashmap enforced from its run 3).*
`frama-c-hashmap` adds a twenty-fifth unit: +19 functions (13 public, four
internal helpers and the two lifetime no-ops; the driver's hash and
equality functions not counted), +4640 obligations, +4585 proved and +55
unproved, 40 inherited and 15 own. The own are filed under VERIFY-039's
fixed-width block (2) and a new block, the probe distance bound (13).
Runs 1 and 2 (173b7a2, 978e4de) gave the same line and names. The card
previously read 24 / 493 / 68922 / 68276 / 646.

*Recomputed 2026-11-01 (VERIFY-052, array.h enforced from its run 3).*
`frama-c-array` adds a twenty-fourth unit: +20 functions, +2887
obligations, +2863 proved and +24 unproved, 16 inherited (cc-slice's 8;
option's 6 and checked.h's 2) and 8 own, filed under VERIFY-017's
byte-view block and VERIFY-008's Category 3. Runs 1 and 2 (23bad5e,
0ae029f) gave the same line and names. The card previously read 23 / 473 /
66035 / 65413 / 622.

*Not recomputed 2026-10-31 (VERIFY-050, VERIFY-051): no pin moved.*
VERIFY-050 moved every proof job into one workflow file per layer
(`proofs-core.yml`, `proofs-semantics.yml`, `proofs-data.yml`), with each
pin unchanged; the dated notes below that cite
`cmake-multi-platform.yml` refer to the file as it was. VERIFY-051 changed
comments only.

*Recomputed 2026-10-31 (VERIFY-049, stack.h enforced from its run 3).*
`frama-c-stack` adds a twenty-third unit: +14 functions, +5783
obligations, +5714 proved and +69 unproved, all 69 inherited (cc-vec's) and
none own. The card previously read 22 / 459 / 60252 / 59699 / 553.

*Not recomputed 2026-10-30 (VERIFY-043 to VERIFY-047): no pin moved.*
These five records add platforms to the test matrix: musl, AArch64 Linux,
C11 to C23, big-endian s390x and bare-metal Arm (compile only). They change
proved code in four places, each without moving a pin:
- `error_in_range` compares through a local `int` (VERIFY-046);
- `CANON_RESULT(_Bool, Error)` replaces `bool` at eight instantiations,
  the same tokens under C99 (VERIFY-044);
- `memory.h`'s `is_aligned_addr` casts through `uintptr_t`, the same type
  as `unsigned long` at x86_64 (VERIFY-047);
- `bits.h` includes `<intrin.h>` only outside Frama-C (VERIFY-047).

The last two are about machine models. Every unit is verified at x86_64
(LP64). `arena.h` is also verified at `gcc_x86_32` (`frama-c-arena-32`).
Since VERIFY-047, `memory.h` and `bits.h` are also run at `msvc_x86_64`
(`frama-c-win64`, LLP64: `long` is 32 bits), each compared, by unproved
name, with its own x86_64 run. Two runs gave the same sets (12 and 31), and
the job is enforced on that equality.

*Recomputed 2026-10-28 (VERIFY-042, vec_fmt.h enforced at CI #1389).*
`frama-c-vec-fmt` adds a twenty-second unit: +2 functions, +5286
obligations, +5239 proved and +47 unproved, 43 inherited or fresh and 4 own,
filed under VERIFY-042's two blocks. The card previously read 21 / 457 /
54966 / 54460 / 506.

*Recomputed 2026-10-27 (VERIFY-041, vec_range.h enforced at CI #1386).*
`frama-c-vec-range` adds a twenty-first unit: +1 function, +5204
obligations, +5159 proved and +45 unproved, all 45 inherited or fresh and
none own. The card previously read 20 / 456 / 49762 / 49301 / 461.

*Recomputed 2026-10-25 (VERIFY-008, the overlap fix; held at CI #1380).*
`mem_regions_overlap` compares the two addresses as `uintptr_t` values, not
the pointers with `<`, which C leaves undefined across objects. Its goals go
from 37 to 31 under WP 29, all proved, as the overlap probe measured, in each
of the eight units that verify memory.h's functions (memory.h, arena.h,
pool.h, region.h, vec, bitset, priority_queue.h, stringbuf.h) and in
arena-32 and the two vec `-CC` units: 48 obligations and 48 proved fewer
over the twenty units, no unproved goal added or removed. Dated notes below
give the pins of their dates.

*Recomputed 2026-10-21 (VERIFY-040 round 2's score).* Summed again from the
twenty pins as CI #1375 holds them, vec's at the line that run measured: +15
obligations, +21 proved and −6 unproved, from CI #1374's 49795, 49328 and 467.
memory.h's `regions_overlap`, stated by `\separated` since 2d36ca1,
`pq_push_result`'s assertion, vec's frames and `bitset_assign`'s early return
closed six of the 467 (VERIFY-040 round 2), the queue's three copies between a
caller's memory and its buffer among them, so that no unproved clause is now
one whose value C leaves undefined at some admitted calls: vec's no-overlap
goal at `append_array`'s copy stays, the byte view, filed under diag.h's
block. The vec, bitset and priority_queue.h rows of the data/ table below, a
note under each of the three summaries, and `docs/traceability.md`'s proof
table are brought to the same pins in the same commit.

*Recomputed 2026-10-20 (VERIFY-040 round 1's score).* Summed again from the
twenty pins as CI #1374 holds them: −6 obligations, +2 proved and −8 unproved,
from the 49801, 49326 and 475 of CI #1373 that the note below gives. vec's
`swap`, deque's `swap` and `bitset_init` closed eight of the 475 (VERIFY-040
round 1), the clause on a struct exchange whose operands may overlap among
them, so that the clauses whose value C leaves undefined at some admitted
calls are the four stated by pointer order across objects. The vec, deque and
bitset rows of the data/ table below, a note under each of the three
summaries, and `docs/traceability.md`'s proof table are brought to the same
pins in the same commit.

*Recomputed 2026-10-20 (VERIFY-039, the main pass's docs-only sweep).* This
card previously read 20 / 456 / 49680 / 48604 / 1076, as recomputed at
VERIFY-035. It is summed again from the twenty enforced CI pins, as CI #1373
held them: +121 obligations, +722 proved, −601 unproved. The movements are
VERIFY-036's and VERIFY-039's, each step in its job's pin comment in
`.github/workflows/cmake-multi-platform.yml` and scored in
`docs/deviations.md`. The per-unit figures are in the roadmap tables below and
in `docs/traceability.md`'s proof table, brought to the same pins in the same
commit; the headers and functions rows do not move. Each of the 475 is pinned
in its job, by count and by name, but for `frama-c-bits`, which pins its
twelve by count and a sample of six names, all twelve named in
`frama-c-bitset`. Each is listed in `docs/deviations.md` under a block that
argues it true for every call the contracts admit, but for five clauses whose
value C leaves undefined at some of those calls, four stated by pointer order
across objects and one on a struct exchange whose operands may overlap: their
blocks argue them wherever C defines them, and the four, across objects, for
the property the order is meant to state. Since 140a6ac the record coverage
job fails a push that leaves a pinned name in no block. The per-header
sections keep the figures and readings of their own rounds; where VERIFY-039
found a reading wrong, a dated note beside it says so, and under the summary
of each unit whose pin has moved a note gives its pin at CI #1373.

*Recomputed 2026-10-03 (VERIFY-035).* This card previously read 19 / 427 /
44580 / 43593 / 987. It is now **summed directly from the twenty enforced CI
pins** rather than carried forward by deltas: the delta chain had missed the
VERIFY-026/027 movements in ptr, memory, arena, pool, region, vec, bitset and
priority_queue.h, and VERIFY-033/034's +20 in arena, pool, region and vec.
The per-unit figures are in `docs/traceability.md`'s proof table, brought to
the same pins in the same commit. **(7) stringbuf.h** (VERIFY-031..035;
enforced from the commit carrying VERIFY-035, pinned from #1322 and #1324)
adds a twentieth unit: +29 functions, +4848 obligations, +4767 proved, +81
unproved — all 81 inherited, **none own**.

*Corrected 2026-08-21.* This card previously read 15 / 315 / 30599 / 29899 /
700 — the state before deque was verified and before the vec F4 confirming
fix landed. Two independent movements are folded in here.

(1) **deque** (VERIFY-019; baseline CI #1234 / 5ae441d, set-identical
#1237 / 08bdf42, enforced #1238 / db0a864, re-confirmed #1239 / 06e4cad
and #1240 / dbf31c3) adds a sixteenth unit: +24 functions, +1668
obligations, +1601 proved, +67 unproved.

(2) The **vec F4 closure** contracted `get_ok`/`get_err` in
`vec_verify.h` at CI #1246 (c427548, 2026-08-17) — a deliberately red
run, the pin still reading 5231 / 5429 and 198 — and the acknowledged
ratchet followed at CI #1247 (43a46b1, 2026-08-18), moving the pin to
5271 / 5467 and EXPECTED_UNPROVED to 196. The two new contracts add 38
goals of their own, all 38 prove, and the two F4 goals flip: +38 total
against +40 proved. See VERIFY-018's DEMONSTRATED note in
`docs/deviations.md`.

Arithmetic: 30599 + 1668 + 38 = 32305; 29899 + 1601 + 40 = 31540;
700 + 67 − 2 = 765.

*Updated 2026-09-29.* This card previously read 18 / 412 / 41933 / 40982 /
951 — the state before range.h was verified. **(6) range.h** (VERIFY-028/029/030;
enforced CI #1317 / 9f7a9d0, name-identical to #1315 and #1316) adds a
nineteenth unit: +15 functions, +2647 obligations, +2611 proved, +36
unproved — all 36 inherited, **none own**. Arithmetic: 41933 + 2647 = 44580;
40982 + 2611 = 43593; 951 + 36 = 987.

*Corrected 2026-09-07.* This card previously read 17 / 371 / 37307 / 36379 —
the state before VERIFY-023 (+6 goals in each of the 7 units including ptr.h,
and 24 residuals closed) and before priority_queue.h was verified (+4584 / +4513).
Before 2026-08-27 it read 16 / 339 / 32305 / 31540 / 765.

(3) **bitset** (VERIFY-020; pinned CI #1260 / 6cb78da at 158, ratcheted
CI #1265 / 4241a10 to 163 after the F2/F5 fixes, re-confirmed CI #1266 /
16d0f0b; **the job's gate was not wired until CI #1285** — see VERIFY-020's
reading note) adds a seventeenth unit: +32 functions, +5008 obligations,
+4845 proved, +163 unproved (5002/4839 before VERIFY-023).

(4) **priority_queue.h** (VERIFY-022; enforced CI #1290 / 63d6705,
name-identical to #1289) adds an eighteenth unit: +41 functions, +4584
obligations, +4513 proved, +71 unproved. The first in-place data/-layer
module; its core operation calls a caller-supplied function pointer from
inside its loops, and the comparator is proved as a verified configuration
over compare.h's 24 built-ins.

(5) **VERIFY-023** (CI #1285) moved seven existing units without adding one:
ptr.h's four address helpers gained an `ensures` each, every TU including
ptr.h grew by 6 goals, and 24 residuals in arena, pool, region and vec that had
been recorded as arithmetic or call-site limits closed. Net: +42 obligations,
+90 proved, −48 unproved.

Arithmetic: 32305 + 5002 = 37307; 31540 + 4839 = 36379;
765 + 163 = 928; then 37307 + 42 + 4584 = 41933; 36379 + 90 + 4513 =
40982; 928 − 48 + 71 = 951. Figures above are the enforced CI pins at
HEAD (63d6705, CI #1290), and match the master table in
`docs/traceability.md` (whose totals run 4 higher on obligations and
proved because that table also carries lifetime.h's 4/4).

The slice.h baseline (367 / 390) carries a higher residual fraction
than the four primitives headers because it is the first Canon-C header
that crosses the C standard library boundary — it calls `memcmp` and
`strlen`, whose ACSL contracts require initialization and danglingness
reasoning that Frama-C 29 has not yet implemented. The 15 slice.h
residuals (3.8% of slice.h's obligations) are therefore not specific
to slice.h's design but are the cost of crossing into libc with the
current verifier; future headers using these functions will incur the
same residuals. See VERIFY-007 in `docs/deviations.md` for the full
classification.

The memory.h baseline (2805 / 2862) is the first Canon-C verification
round where inherited residuals from the substrate exceed memory.h-own
residuals: 23 of memory.h's 43 unproved goals are byte-identical to
goals already documented in VERIFY-002 (checked.h), VERIFY-006 (ptr.h),
and VERIFY-007 (slice.h), re-emitted in memory.h's run because
memory.h includes these headers transitively. The 20 memory.h-own
residuals fall into three categories: 5 \fresh/\freeable allocation
reasoning goals (mem_alloc/free/array_checked), 9 bitwise-alignment
integer theory goals (mem_align/is_aligned/get_alignment), and 6
memcmp call-site danglingness goals (mem_compare/equal/equal_bytes).
The initialization sub-class formerly counted here (6 goals) was closed
in VERIFY-012 by an explicit `\initialized` precondition; the remaining
20 are rooted in the `\dangling`/`\fresh`/`\freeable` feature gaps that
Frama-C 29 has not implemented. See VERIFY-008 in
`docs/deviations.md` for the full classification.

The 23:20 inherited:own ratio is the first quantitative data point
for the composable-verification thesis: substrate residuals propagate
without amplification across composition layers, and a layer that
builds on multiple already-verified headers inherits their residual
fingerprints unchanged. The 23 inherited residuals are byte-identical
between memory.h round 2 (before contract-shape fixes) and memory.h
round 3 (after fixes) — the round 3 fix removed 10 contract-shape
residuals and zero inherited ones, confirming that contract-level
edits do not perturb the substrate's residual surface.

The arena.h baseline (3369 / 3472) is the third Canon-C verification
data point and the first to demonstrate propagation through two
composition layers. arena.h includes memory.h, which transitively
includes ptr.h, slice.h, checked.h, and contract.h. arena.h's 43
inherited residuals are byte-identical to memory.h's full 43-goal
residual surface (memory.h's 23 inherited + memory.h's 20 own), and
arena.h adds 46 own residuals of its own across four categories:
8 ptr_span call-site residuals at arena_alloc / arena_alloc_aligned
(downstream of VERIFY-006's empty `nonnull` behaviors), 26
arithmetic-chain residuals at arena_alloc / arena_alloc_aligned (the
deepest residual class, arising from the deliberate readable form of
the `arena_can_fit` predicate), 10 wrapper-delegation residuals on
the zero/try variants, and 2 arena_free_bytes helper call-site
residuals. The 43:46 inherited:own ratio confirms the composable
verification claim at a third composition layer — substrate residuals
propagate without amplification, and arena.h is the first header to
observe propagation through two layers of composition (substrate →
memory.h → arena.h). See VERIFY-009 in `docs/deviations.md` for the
full classification.

The pool.h baseline (3775 / 3902) is the fourth Canon-C verification data
point and the first to observe residual propagation across a two-hop
transitive include. pool.h includes arena.h, which transitively includes
memory.h, ptr.h, slice.h, checked.h, and contract.h. pool.h's 89 inherited
residuals are byte-identical to arena.h's full 89-goal residual surface
(arena.h's 43 inherited + arena.h's 46 own), and pool.h adds 24 own residuals
across four categories: 5 pool_invariant-establishment arithmetic residuals at
pool_init (3 of them LIMITATION-SUSPECTED pending a manual invariant review),
6 ptr_elem-cascade residuals at pool_alloc / pool_get / pool_get_const
(downstream of VERIFY-006's empty `nonnull` behaviors), 5 bytes_from / mem_zero
call-site residuals on pool_alloc_zero / pool_as_bytes / pool_reserved_bytes,
and 8 arena-delegation + reset-wrapper residuals on pool_alloc_zero /
pool_reset / pool_reset_secure. The 89:24 inherited:own ratio is the most
lopsided yet — a direct consequence of pool.h sitting atop the deepest
substrate stack verified to date while adding the thinnest own surface: pool.h
reserves its region once at pool_init and computes slots by fixed-stride
ptr_elem, so it has no per-allocation alignment-pad arithmetic and arena.h's
26-goal cat 2b arithmetic-chain residual class does not recur in pool.h's own
surface. See VERIFY-010 in `docs/deviations.md` for the full classification.

> **Correction (2026-10-20, VERIFY-039).** The four baseline paragraphs above
> are as first written, each at its header's baseline. Their readings of the
> residuals as the cost of the verifier's feature gaps do not all hold. Of
> slice.h's fifteen, seven were false for calls the contracts admitted,
> memcmp's four `valid_*` preconditions at a zero length and strlen's string
> requirement (G17) and contract.h's handler pair (G14), and all seven closed
> at CI #1368. slice.h's eight danglingness goals, and memory.h's six, were
> false for admitted calls too until G13's repair (7624d8c), since which each
> caller requires that no byte it compares hold a dangling address; they hold
> for every admitted call and wait on WP's `\dangling`. Of memory.h's twenty
> own, the two allocation frames were false, `assigns \nothing` where libc
> lets malloc and free change the heap's state, and closed at G18 (806bdeb);
> `mem_is_aligned`'s two need a clause that `ptr_is_aligned`'s contract omits;
> and one integer-theory goal, an overflow at an address with only its top bit
> set, was false and closed at VERIFY-036 F1. arena.h's own categories, and
> pool.h's 2b, 2c and 2d, were read again and closed by VERIFY-023, VERIFY-036
> and VERIFY-039; pool.h's 2a keeps one goal, `pool_init`'s division bound, as
> their sections' notes say. The ratios stand as measured.

A note on totals: the 44580 obligation count is the row-sum of
each header's own WP-relevant goals — checked.h's 1755, bits.h's
757, compare.h's 208, ptr.h's 1959, slice.h's 394, memory.h's 2872,
arena.h's 3527, pool.h's 4009, region.h's 3698, error.h's 65,
option's 223, result's 215, borrow.h's 2458, diag.h's 3060, vec's
5473, deque's 1668, bitset's 5008, priority_queue.h's 4584 and range.h's 2647 (each
counted in full because each header was
verified atop its full substrate, with no separate substrate-free
measurement available for downstream headers). The CI WP steps for
downstream headers report larger numbers because their runs include
substrate via `#include` — for instance, ptr.h's CI step reports
1949/1959 (1943/1953 before VERIFY-023) due to checked.h growth at c3df659. Those +214 obligations
are checked.h's, not ptr.h's, and are counted in checked.h's row
above; double-counting them would inflate the aggregate.

> **Correction (2026-10-20, VERIFY-039).** This note describes the card as it
> stood at 44580, and reads each row as its header's own goals. Since
> VERIFY-035 the card sums the enforced pins, each its unit's full-run figure
> with the substrate goals the unit re-emits, as the card's obligations row
> says. At CI #1373 the twenty pins count checked.h's 1755, bits.h's 757,
> compare.h's 208, ptr.h's 1958, slice.h's 398, memory.h's 2879, arena.h's
> 3556, pool.h's 4076, region.h's 3730, error.h's 65, option's 228, result's
> 213, borrow.h's 2465, diag.h's 3058, vec's 5569, deque's 1673, bitset's
> 5041, priority_queue.h's 4688, range.h's 2652 and stringbuf.h's 4832
> goals: 49801.

> **Note (2026-10-20, VERIFY-040 round 1).** At CI #1374 deque's pin counts
> 1665 goals and bitset's 5043, the others as above: 49795.

> **Note (2026-10-21, VERIFY-040 round 2).** At CI #1375 vec's pin counts
> 5574 goals, bitset's 5052 and priority_queue.h's 4689, the others as at
> CI #1374: 49810.

> **Note (2026-10-25, VERIFY-008, the overlap fix; held at CI #1380).**
> memory.h's pin counts 2873 goals, arena.h's 3550, pool.h's 4070,
> region.h's 3724, vec's 5568, bitset's 5046, priority_queue.h's 4683 and
> stringbuf.h's 4826, the others as at CI #1375: 49762.

---

## The proved configuration

Every claim in this record, "verified", "proved", "no run-time error", is
about the code Frama-C sees: each unit's file as its job preprocesses it,
analysed by the tools below. This section states that configuration and the
differences from shipped builds known when it was written (2026-11-04, at
530381c; the Coq proofs, the paragraphs on who checks the tools, "Tools
that are themselves verified" and VERIFY-064's measure of the provers'
agreement added 2026-11-09). A change to a job's flags,
to a `__FRAMAC__` branch or to the toolchain pins changes it.

### The tools, and what is trusted

- **Pinned** in `.github/actions/framac-setup` and overridden by no job:
  Frama-C 29.0 with WP, Alt-Ergo 2.6.3, Z3 4.15.2 and CVC5 1.2.1 through
  Why3 1.7.2, on OCaml 4.14.2. `docs/frama-c.md` sets it beside the
  current release, 33.0, and audits the plugins CI runs, what each leaves
  out, those it does not run, and the dispositions that no longer held
  (VERIFY-255 to VERIFY-258).
- **Every proof job** of `4`, `5` and `6` runs `-wp -wp-rte -wp-split
  -wp-prover alt-ergo,z3,cvc5 -wp-timeout 120` on every function of its unit
  (none sets `-wp-fct`), with the memory model Typed (checked, saturating,
  bits, lifetime, error, option, result, deque, range) or Typed+Cast (the other
  units). `7`'s eighteen families run the same, some with 180 or 300 s a goal,
  and the eleven of them that prove what no other job does, `vec_slice`, `pq`
  and `algo/`'s nine, on their own functions alone (`-wp-fct`). `frama-c-diag`
  adds `-variadic-no-translation`, without which diag.h's stdio declarations do
  not bind. A goal counts as proved if WP's simplifier, Qed, closes it or one
  prover proves it. No goal needs a second prover to agree, and WP's statistics
  credit each goal to one prover.
  VERIFY-064 ran each unit once with each prover alone (at e67b050). Of the
  26 units' 73974 goals, WP counts 3099 without a proof obligation
  ("Terminating" and "Unreachable") and Qed closes 61630. Of the 8553 that
  need a prover, all three prove 8079 each alone, two prove 329, and one
  prover alone proves 145, which are 39 goals, listed there (Z3 alone for
  most of them). The other 692 are the residuals. Alone, Alt-Ergo proves
  72924 of the goals, Z3 73173 and CVC5 73130, against the 73282 they
  prove together. Since VERIFY-065, `13 · Prover agreement` measures it
  again on every push that can change it, for the units the push can
  affect, and fails when a unit's unproved goals are not its job's pinned
  names, or when the goals one or two provers prove differ from its pins
  (`tools/agreement/`). A proof that takes a prover over 30 s is left out
  of that comparison: such proofs can time out on the next run, and some
  took over 100 s. Two of them were the only proof of their goal,
  Alt-Ergo's of `vec_int_extend_from_range`'s loop invariant 5, parts 3 and
  4, at up to 89 s and 38 s, and up to 97 s of WP's 120 with the three
  provers at once. VERIFY-079 gave the loop an assertion, `kept`, that the
  earlier slots keep their values across the store: CVC5 proves it in under
  a second, and Alt-Ergo the two parts from it.
- **Twelve of bits.h's goals are proved in Coq** (VERIFY-061): Coq 8.18.0
  with Why3's Coq library, why3-coq 1.7.2. `12 · Coq: bits.h` compiles each
  committed proof script and has WP accept it for its goal at x86_64 and the
  nine machine models below. Coq's kernel checks every step of those proofs.
  What they prove, though, is the goal as WP generated it and Why3 printed
  it for Coq, and the scripts rest on WP's axioms for its integer and bit
  operations, which `tools/coq/replay.sh` checks are declared in the scripts
  themselves.
- **core/primitives/'s functions, and core/memory.h's, core/arena.h's,
  core/pool.h's, core/region.h's, core/slice.h's and core/ownership.h's,
  are checked by CBMC, and `algo/`'s, and those of data/ and semantics/
  whose goals WP leaves unproved, and data/hashmap/'s** (VERIFY-214 to
  VERIFY-222, VERIFY-227, VERIFY-228, VERIFY-259 to VERIFY-262, VERIFY-311,
  VERIFY-369, VERIFY-370, VERIFY-374, VERIFY-412, VERIFY-416), bits.h's eighteen, checked.h's
  thirty-five, saturating.h's thirty but four products of 64 bits, which no solver tried
  decides in minutes, compare.h's twenty-four, ptr.h's
  twenty-one, contract.h's three, lifetime.h's `canon_lifetime_next_id_`,
  memory.h's twenty-seven, arena.h's twenty-three, pool.h's twenty-one,
  region.h's twelve, slice.h's forty-one, ownership.h's eight, the
  vector's six whose goals `frama-c-vec` leaves unproved, Option's six
  and Result's five whose goals `frama-c-option` and `frama-c-result`
  leave unproved, the bitset's twelve whose goals `frama-c-bitset`
  leaves unproved, and the nine their proof jobs leave goals in of the
  hashmap, array.h, borrow.h, vec_fmt.h and the priority queue:
  CBMC 5.95.1, Ubuntu 24.04's, in `18 · CBMC`,
  each function against a specification of it written in `tools/cbmc/`
  apart from its contract and its code, for every input, on GCC's
  builtins and on the fallback WP proves, with CBMC's checks of undefined
  behaviour, and for ptr.h of pointer arithmetic. Where bits.h's contracts
  give a range (popcount, clz, ctz, ffs, fls), CBMC checks the whole;
  checked.h's results against the exact ones; compare.h's results, whose
  contracts give a range, against the order each promises; ptr.h's
  alignments by shifts, and its offsets, differences and ranges by offsets
  in one object of any size below 2^56 bytes. contract.h's as built, hosted
  and freestanding, which no proof sees: the default handler's stdio body,
  for which the proofs build a loop, ends in `abort()`, and
  `contract_fail_`, which the proofs build without, calls the handler once
  with the arguments as given, then stops. lifetime.h's ids at the three
  atomic levels a GCC build reaches, where WP proves level 4 alone, for
  every value of the counter, with one thread: two calls in a row give two
  ids, neither of them `REGION_ID_STATIC` (VERIFY-384). memory.h's on ranges
  of up to 16 bytes in one object or two, an allocation's size any: what
  memory.h says each does, and a contract failing exactly where a
  precondition it checks is broken; among them what eleven of the
  seventeen goals of memory.h's own WP leaves unproved state, in another
  form, the allocations' objects and mem_free's freeing, the alignments'
  results and mem_is_aligned's, all but memcmp's six of danglingness.
  arena.h's for any arena its invariant allows, its buffer at any address
  modulo 16, release and with its debug counters and lifetime token: an
  allocation fits exactly when the offset, the padding and the size come
  to at most the capacity, and its block starts at the aligned address;
  and a contract fails exactly where a precondition it checks is broken.
  pool.h's release and debug: `pool_init` on any arena its invariant
  allows, for sizes up to 512 bytes and counts up to 32 and either above
  `CANON_ARENA_MAX_SIZE`, succeeds exactly when the slots fit after the
  arena's padding, the size rounded and the product as `mem_align` and
  `checked_mul` give them, its count then at most `CANON_USIZE_MAX` over
  its slot size, the one goal of pool.h's own WP leaves unproved; the
  other twenty for any pool of up to 32 slots of up to 512 bytes, an
  allocation the next slot or `NULL` for a full pool, `pool_get` the slot
  at an index, a reset emptying the pool and reserving its region again,
  each id drawn the one `lifetime.h`'s generator gives; and a contract
  failing exactly where a precondition it checks is broken. region.h's on
  five paths, for any Region its invariant allows and two hooks that keep
  `region_hook_rule`: `region_end` calls each hook below `num_hooks`, last
  first, with its context, clears its slot and ends, and resets the arena
  attached when it was called, whatever a hook stores, what the six goals
  of region.h's own WP leaves stand for, for those hooks; the id
  `region_begin` gives is the Region's address, or under
  `CANON_LIFETIME_DEBUG` the generator's next (VERIFY-384); and a contract
  fails exactly where a precondition it checks is broken. slice.h's on
  three paths, its twenty-seven functions and the fourteen `DEFINE_SLICE`
  generates, at `i32` and at a struct of three bytes, on views into
  objects of up to 16 bytes: a sub-view clamped to the length or empty;
  two views equal exactly when their lengths and bytes are, two empty
  ones wherever they point, the full equality the contracts leave to the
  tests (VERIFY-007); a prefix or suffix found exactly when its bytes are
  there; a C string's characters before its NUL; and a contract failing
  exactly where a precondition it checks is broken. ownership.h's on two
  paths, as built and under `CANON_NO_REQUIRE`, the five `DEFINE_OWNED`
  generates and the three `DEFINE_BORROWED` generates, at `i32`, which no
  proof covers: a wrapper made from a pointer holds it; `unwrap` returns
  the held pointer and leaves the wrapper consumed, and a second `unwrap`
  breaks its contract; `borrow` and `get` return it and leave the wrapper
  as it was; `drop` frees the held pointer once, with the function given,
  `NULL`s it, and leaves a wrapper that holds `NULL` alone; and a contract
  fails exactly where a precondition it checks is broken.
  The vector's six (VERIFY-259, '87's first part, the author's choice),
  `vec_int_fill`, `vec_int_insert`, `vec_int_remove`,
  `vec_int_append_array`, `vec_int_alloc` and `vec_int_free`, at `int` as
  `frama-c-vec` instantiates it, are the functions in which that unit
  leaves its 48 own goals: frames, the preconditions of their calls to
  `mem_move`, `mem_copy`, `mem_free` and `vec_int_init`, memory
  accesses, postconditions and `fill`'s termination, `fill`'s 24 proved
  under `-CC` (`cc-vec`), the other 24 unproved there too. CBMC checks the functions, not those goals
  one by one, on two paths, as built and under `CANON_NO_REQUIRE`, the
  build the proofs make: for `NULL`, and for any vector its invariant
  allows of up to 8 elements at any offset in an object of 8, what
  `vec_impl.h` says each does, the elements it writes and every other as
  it was, its errors in their order, an error changing nothing;
  `alloc`'s buffer, for any capacity, its own heap object at offset 0,
  or the empty vector, nothing left allocated; `free` freeing what
  `alloc` gave, at any length its capacity allows; and no contract
  failing under their preconditions. The harnesses avoid two forms CBMC
  5.95.1 misjudges, as measured: a `memmove` or `memcpy` of a size it
  keeps symbolic into an object allocated as `int`s, after which it
  finds the elements written as they were, and `remove`'s shift where
  the vector's address is `malloc`'s or may be `NULL`; so their objects
  are allocated by their size in bytes, and the vector is a static
  object, `NULL` given in a call of its own.
  Option's six combinators at `int`, `map`, `and_then`, `or_else`,
  `filter`, `combine_with` and `eq`, and Result's five at `(int, VErr)`,
  `map`, `map_err`, `and_then`, `or_else` and `eq` (VERIFY-260, '87's
  second part, the author's choice), are the functions in which
  `frama-c-option` and `frama-c-result` leave their goals, six each, each
  the run-time check at a call through the caller's pointer,
  `\valid_function`, which WP 29 does not implement; the copies the
  other units inherit at other types are the same macro bodies. CBMC
  checks them on one path, for any Option or Result and a callback `NULL`
  or one of two that record their call, one of the two where the
  contract's precondition says the combinator calls it: what
  `option_defn.h` and `result_defn.h` say each gives, the callback called
  exactly there, once, through the pointer given, with the values as
  they are, and nowhere else; and at each call through the pointer, its
  own checks: not `NULL`, not invalid, freed or dead, within its object,
  not an integer, and one of the functions of its type the program takes
  the address of, `\valid_function` in CBMC's terms.
  The bitset's twelve (VERIFY-261, '87's third part, the author's
  choice), `bitset_init`, `_clear_padding`, `_set`, `_clear`, `_toggle`,
  `_clear_all`, `_set_all`, `_find_next`, `_find_next_option`,
  `_as_bytes`, `_as_cbytes` and `_as_borrowed_bytes`, are the functions in
  which `frama-c-bitset` leaves its 21 own goals. CBMC checks them on two
  paths, as built and under `CANON_NO_REQUIRE`, for `NULL`, a Bitset
  whose words are `NULL`, and any live one of 1 to 192 bits, its padding
  zero where the function requires it: what `bitset.h` says each does,
  the bit it writes and every other kept, `find_next` the least set bit
  above `prev` and below the capacity or `BITSET_NPOS`, which its
  contract cannot state, `bits_ctz` being specified by its range alone;
  no word past the word count written; and a contract failing exactly
  where a precondition it checks is broken. Its words are allocated by
  their size in bytes: into an object CBMC 5.95.1 types as `u64`s, a
  `memset` of a size it keeps symbolic leaves a word it writes as it was,
  as measured, the form `vec.c` avoids for `memmove`.
  The last nine (VERIFY-262, '87's last part, the author's choice): the
  hashmap's masks, `hm_home` and until VERIFY-414 `hm_wrap`, whose bound the
  provers do not take from a bitwise AND, a slot below the capacity for any
  capacity and for a power of two, the only one `hashmap_init` accepts, the
  remainder; array.h's `equal`, `as_bytes` and `as_cbytes` at `(int, 8)`,
  on two paths, their goals `memcmp`'s and the byte views' preconditions;
  borrow.h's `borrowed_bytes_eq` and `borrowed_str_eq`, true exactly
  for the same length and the same bytes, their goals `\dangling`, which
  WP 29 does not implement; vec_fmt.h's `vec_int_to_stringbuf_cb`, each
  element passed in order to the callback up to the first call that
  returns false; and the priority queue's `pq_cmp_`, the comparator
  called once with the two elements and the context, its goal
  `\valid_function`. Every goal WP leaves of its own in `data/` and
  `semantics/` is then in a function CBMC checks, at the type its proof job
  proves, `cc-vec_struct`'s, the vector's at a struct type, at `int`, the
  same macro body. Since VERIFY-369 so are the nine goals left in vec.h's
  views and the priority queue's typed functions: `vec_int_as_bytes`, and six
  of the queue's at `int`, on queues of up to 4 elements, each keeping the
  queue ordered and its elements.
  `algo/`'s 21 generic functions (VERIFY-370) and the 19 typed ones that its
  macros make, at `int` (VERIFY-374), whether WP leaves them a goal or not:
  each function's whole result against what its header says, for any predicate,
  comparator, mapping and fold's step that keep to their contracts, on arrays
  of up to 5 elements, the longer sorts of 10 and 16, and on slices of up to 4.
  data/hashmap/'s sixteen (VERIFY-412), on any sound map of up to 4 slots: which
  element a call finds.
  Nine of the priority queue's (VERIFY-416), on any queue of up to 7 elements,
  for any comparator: which element is in front, and that no call loses one.
  It shares no code with
  Frama-C, Why3 or the provers: a second method, bit-precise, over the
  same functions. It trusts CBMC, its SAT solver (MiniSat 2.2.1) and its
  models of GCC's builtins, of pointers and of calls through them to
  functions, of `fprintf` and `fflush`, of
  `malloc`, `free`, `memcpy`, `memmove`, `memset` and `memcmp`, and of the
  atomic operations, the harnesses' stubs of `abort()` and
  `__builtin_trap()`, Z3 4.8.12 (Ubuntu's) for the seven runs it solves,
  checked.h's wider multiplications, ptr.h's `ptr_elem` and
  `ptr_elem_const` and memory.h's `mem_alloc_array_checked`, and the
  preprocessor, the runner's `gcc -E`. Four runs
  of checked.h's multiplications no solver tried decides; WP and the tests
  hold them. One property CBMC 5.95.1 reports false, `ptr_diff`'s negative
  differences as a signed overflow, is set aside strictly: it must fail
  and every other hold (VERIFY-217). lifetime.h's
  `canon_lifetime_inc64_cas_`, MSVC's loop at x86, is in no build CBMC
  reaches; the Win32 job's `lifetime_test` runs it (VERIFY-218).
- **CBMC's harnesses of `core/` are checked by a second model checker
  too, CPAchecker 4.3** (VERIFY-229 to VERIFY-247, `19 · CPAchecker`), on
  CBMC's harnesses, unchanged, through `tools/cpachecker/shim.h`, which
  writes CBMC's idioms in SV-COMP's: each harness and the false claim
  CPAchecker's entry function in turn, with its default configuration,
  which runs analyses side by side, k-induction, interpolation, predicate
  abstraction and value analysis in most cases, not bounded model
  checking alone, within SV-COMP's 900 s of CPU. All eighteen harnesses
  are held TRUE and the false claim FALSE: `harness_bits_popcount`, the
  SWAR algorithm's 64-bit multiply against a loop of 64 iterations,
  UNKNOWN within 300 s in run 1, TRUE within 900 s, in 328.4 s
  (VERIFY-230), is held since VERIFY-231. Of `checked.h`'s thirty-five
  harnesses, on its proved fallback, thirty-one are held TRUE and the
  false claim FALSE (VERIFY-232, VERIFY-399); the four 64-bit
  multiplications checked against a 128-bit product, three UNKNOWN at 900 s
  and the one at `i64` the same as `isize`'s, are the four CBMC leaves
  undecided, and are not run (VERIFY-231). `compare.h`'s twenty-four, on
  its one path, the floating ones with glibc's tests of NaN, are held
  TRUE and its false claim FALSE (VERIFY-233, VERIFY-234).
  `harness_bits_popcount` has 1800 s of CPU of its own, having used 734.8
  to 826.6 s of 900 (VERIFY-234). On GCC's builtins (VERIFY-235,
  VERIFY-236), eleven of `bits.h`'s eighteen are held TRUE,
  `harness_bits_popcount`, through `__builtin_popcountll`, among them, and
  the seven through `__builtin_clzll`, `__builtin_ctzll` and
  `__builtin_bswap16` to `64`, FALSE where CBMC verifies them, are set
  aside strictly, CPAchecker's false reports, each run and held FALSE;
  thirty of `checked.h`'s thirty-five are held TRUE, and its five
  multiplications of 32 bits and more through `__builtin_mul_overflow`,
  UNKNOWN at 900 s, are not run. Each false claim, and each harness set aside, is held FALSE
  at its claim, the condition CPAchecker names (VERIFY-236, VERIFY-237);
  beside `checked.h`'s false claim it names, first, `checked.h`'s own
  assertion "(result) != (void*)0", which no path from it fails, a false
  report. Under CPAchecker's own signed-overflow analysis too,
  `--predicateAnalysis--overflow`, the check CBMC makes with
  `--signed-overflow-check`, each harness but the undecided is held TRUE,
  and a control that overflows FALSE at its line (VERIFY-238,
  VERIFY-239). `ptr.h`'s, `contract.h`'s and `lifetime.h`'s harnesses,
  `core/primitives/`' three other headers CBMC checks, are measured on
  CBMC's paths, both checks (VERIFY-240), and held (VERIFY-241): all of
  `ptr.h`'s; `contract.h`'s but three overflow runs it leaves UNKNOWN;
  `lifetime.h`'s on `plain`, its control too since VERIFY-384 (until then
  its claim held from the counter's initializer, where CBMC's
  `--nondet-static` starts it anywhere); its `c11` and `gnu` paths, where
  CPAchecker stops with an exception, stay measured. The allocators'
  harnesses, `core/memory.h`'s,
  `arena.h`'s, `pool.h`'s, `region.h`'s, `slice.h`'s and `ownership.h`'s,
  are measured on CBMC's paths, both checks, but three of `memory.h`'s,
  whose claims use CBMC's own pointer primitives (VERIFY-242). Of those,
  `arena.h`'s and `pool.h`'s on `release` are held (VERIFY-243): sixteen
  and seventeen TRUE, their false claims FALSE at their claims, and under
  the signed-overflow analysis twenty each; those CPAchecker leaves
  UNKNOWN are not run. The rest stay measured: CPAchecker reads
  `memory.c`'s source since the shim declares CBMC's own primitives, and
  `ownership.c`'s since one conditional there is an `if`; beside each
  `debug` path, where CPAchecker stops at `lifetime.h`'s GCC atomics, one
  without them is measured (VERIFY-243). `ownership.h`'s eight are held
  TRUE on both paths, both checks, and `arena.h`'s and `pool.h`'s on that
  path without atomics as on `release` (VERIFY-244). For `slice.h` and
  `memory.h` CPAchecker's default configuration selects a value analysis,
  which takes `malloc`'s object for an unknown value and finds `slice.h`'s
  false claim TRUE, a counterexample CBMC finds missed (VERIFY-243); they
  are measured under its predicate analysis too (VERIFY-244), which
  refutes `slice.h`'s false claim, told to handle `memcpy` (VERIFY-245).
  `region.h`'s harnesses are TRUE under the signed-overflow analysis on
  its five paths without atomics, held since VERIFY-245, each path in a
  job of its own; since VERIFY-247 its claims too, fourteen held TRUE,
  those two runs on the same input left UNKNOWN at 900 s, or found TRUE
  past 600 s of CPU, not run. Under the predicate analysis, since
  VERIFY-247, `slice.h`'s thirty-four on each path (VERIFY-400) and `memory.h`'s six
  are held TRUE, what reached the limit not run, and the seven FALSE
  where CBMC verifies the claim set aside, each held FALSE at its claim;
  their signed-overflow checks are held, every harness TRUE. "CBMC and
  CPAchecker, side by side", below, sets out what each checks, and each
  run, unit by unit and path by path (VERIFY-253).
  It reads `algo/`'s harnesses too, since VERIFY-371: under its signed-overflow
  analysis each of the 40 is held TRUE (VERIFY-373, VERIFY-377), and their
  claims are measured and held by nothing, UNKNOWN or stopped by an exception
  in its solver's library (VERIFY-372, VERIFY-375). It trusts
  CPAchecker 4.3 and its SMT solvers, the Java runtime, the preprocessor,
  and the archive from its Zenodo record, held to its pinned SHA-256.
- **Trusted, not proved:**
  - the Frama-C kernel, its RTE and Variadic plugins, and WP's generation of
    the goals and its memory models;
  - Why3 and its prover drivers, and the three provers. Why3 1.7.2 registers
    the pinned Alt-Ergo and Z3 with a "version not recognized" warning, and
    CVC5 is registered by hand (`action.yml` says why);
  - the preprocessor: Frama-C runs `gcc -E` on the runner, with its own libc
    headers in place of the system's (`-nostdinc`);
  - Frama-C's specifications of the C library functions the units call,
    `memcpy`, `memmove`, `memset`, `memcmp`, `strlen`, `malloc` and `free`
    among them;
  - three declarations the project adds for Frama-C only: the trusted
    axioms of diag.h's `snprintf` and `fprintf` (VERIFY-017) and
    stringbuf.h's `vsnprintf` (VERIFY-031), which merges with Frama-C's own
    specification of it;
  - what the proofs of `algo/` say of a function the caller gives, in
    declarations for Frama-C only: that it writes nothing, or its result alone
    (`compare.h`, `map_impl.h`, `fold.h` and the drivers of `algo/`), and that
    a mapping's result is made of its element's bytes and of the context
    pointer, an axiom of `map_impl.h` (VERIFY-383), which says what the `reads`
    clause of the same function says and WP does not use. The sorts' proof
    says two things more, axioms of `sort_impl.h` (VERIFY-388): that a
    comparator's answer is made of the two elements' bytes and of the context
    pointer, and that one which puts an element after another does not put the
    other after the one. A function that does otherwise, one that counts its
    own calls say, is outside these proofs.

None of these tools is itself formally verified. No proof checks Frama-C,
WP, Why3 or the provers against a semantics of C or of logic. Coq's kernel,
which checks VERIFY-061's proofs step by step, is small and widely reviewed,
but it is trusted too. The tools are mature and used in industrial work, and
soundness bugs, which let a false goal be proved, have still been found in
SMT solvers over the years. What the project adds on its own side:
- three provers, so that a goal one of them cannot prove another often can.
  Since one prover suffices, they guard against a prover that proves a false
  goal only where they agree, and not against a fault they share, in WP's
  goals or Why3's translation. VERIFY-064 measured where they agree: all
  three on 8079 of the 8553 goals that need a prover (94.5%), two on 329,
  and 145 (1.7%) rest on one prover. The 61630 goals Qed closes, and the
  3099 WP counts without a proof obligation, rest on WP alone;
- pins on every proof job, which fail when a proved or unproved goal
  changes without a record;
- probes that test what the tools do, and found real gaps: the pointer
  probe (VERIFY-057) and Eva's runs in VERIFY-039's G13 and G17;
- every unproved goal named, with its argument, in `docs/deviations.md`;
- tests, sanitizers, fuzzing, coverage and builds by other compilers, CompCert
  among them (see "The other builds"), none of which shares the provers'
  code.

So "proved" in this record means: proved by Frama-C 29's WP with Alt-Ergo,
Z3 and CVC5 (and, for bits.h's twelve goals, Coq), in the configuration of
this section, with the tools above trusted.

It is said of the C source. A compiler, an assembler and a linker come after
it. No proof here covers them, and what stands for them is that the tests are
built and run with many. One of those compilers is itself proved, CompCert, from
C to the assembly it prints; what would check the last step, a program's
executable against that assembly, is Valex, for a program and not for a
library of headers (`docs/for-future.md`).

### What "no run-time error" covers

`-wp-rte` adds a goal at each operation its options name. The jobs set none
of the kernel's `-warn-*` or `-rte-*` options, so Frama-C's defaults apply.
The lists below are those defaults as `frama-c -kernel-h` and `-rte-h` print
them; they were read from Frama-C 25, and the jobs run 29.0.

**Checked:**
- memory accesses through pointers and arrays;
- division and modulo by zero;
- signed overflow;
- shifts by a negative or too wide amount, and left shifts of negative values;
- conversions from floating point to integer;
- calls through function pointers;
- reads of `_Bool` objects holding other values;
- non-finite floating-point results;
- conversions of a pointer to an integer type too narrow for it.

A goal added is not a goal proved: the goal at a call through a function
pointer states `\valid_function`, which WP 29 does not implement, and those
goals are filed as residuals.

**Not checked**, among the behaviours C leaves undefined:
- **Pointer values** computed or read outside their object (6.5.6p8) or
  after it ends (6.2.4p2). Only `-warn-invalid-pointer` checks them, and no
  proof job sets it. The pointer probe of VERIFY-057, an experiment and not
  a gate, sets it for 26 of the main proof jobs' 28 units, all but
  compare.h's order and saturating.h, whose unit came after it (VERIFY-316), and not for the -CC families or the machine-model
  jobs, when its script, `probes.yml`, the
  toolchain setup, ptr.h, vec, deque, stack.h or the drivers change.
  VERIFY-058 repaired the false goals its first run found in ptr.h's three
  offsets, in twelve units. VERIFY-062's phase A closed the 19 reads of a
  container's own pointer: vec's and deque's pointer is NULL exactly when
  the capacity is 0. Its phase B closed 4 queries' reads: the queue's byte
  views require `pq_wf` or no buffer, and stringbuf's and region's queries
  require their stored pointer to point to an object that still exists.
  VERIFY-063 closed borrow's handles the same way, and kept the callers'
  contexts, which a caller may set to any value, with their argument. At
  `9 · Probes` #11, 1037 of its 1073 goals are proved. The 36 unproved
  are 14 names, each kept with its argument: I 2, the callers' contexts 6,
  T 3 and V 3.
- **Relational comparison and subtraction of pointers into different
  objects** (6.5.8p5, 6.5.6p9): no goal checks them. Until VERIFY-059,
  ptr.h's `ptr_in_range` and `ptr_range_in_range` documented that their
  pointers must be in one allocation and their contracts did not state it,
  so the proofs admitted calls that compared pointers into different
  objects, and in the second subtracted them. They now compare `uintptr_t`
  addresses, as `mem_regions_overlap` has since 6fb8442, so their results
  are implementation-defined (6.3.2.3p6), not undefined.
- **Reads of uninitialised objects**: `-rte-initialized` is off unless a
  function is named to it. Some reads are covered by the C library's
  specifications: Frama-C's `memcmp` requires both ranges initialised.
- **Unsequenced side effects** (6.5p2): `-unspecified-access` is off.
- **Concurrency.** WP models none. `docs/thread-safety.md` states the
  library's concurrency contract, and no proof covers it. One part, the
  generation of lifetime tokens, is tested by `lifetime-token-concurrency`:
  no duplicate token at atomic levels 1 and 2, no ThreadSanitizer race at
  level 2, and the race reported at level 4, its positive control.

Not undefined, and not checked: unsigned wraparound, defined by C;
conversions to an unsigned type, which reduce modulo 2^N (6.3.1.3p2);
conversions out of range to a signed type, and right shifts of negative
values, which are implementation-defined (6.3.1.3p3, 6.5.7p5).

### What the preprocessor gives Frama-C

**`-DCANON_NO_REQUIRE -DNDEBUG`, in every job.** `require`, `require_msg`,
`ensure` and `ensure_msg` expand to `((void)0)`, and so does checked.h's
`CHECKED_ASSERT_RESULT`. The checks are not part of what is proved. The
ACSL contracts state the conditions the proofs assume, not always in the
form the checks test: `mem_copy`'s check tests the `uintptr_t` overlap, and
its contract states non-overlap with `\separated`. In shipped builds:
- `require` and `require_msg` run in every build without
  `CANON_NO_REQUIRE`;
- `ensure` and `ensure_msg` run with `CANON_STRICT`, and otherwise in
  builds with neither `NDEBUG` nor `CANON_NO_REQUIRE`;
- `CHECKED_ASSERT_RESULT` checks in builds with neither `CANON_NO_REQUIRE`
  nor `NDEBUG`, and is nothing in the others. It checks with contract.h's
  `require_msg` where contract.h was included first, as ptr.h includes it,
  and with `<assert.h>`'s `assert` otherwise; before VERIFY-059, with
  `assert` alone.

A check that holds lets the proved code run after it. A check that fails
calls the contract handler. The default handler aborts. A handler of the
caller's own is required not to return, and nothing enforces it: if it
returns, the function runs on with its precondition false, outside the
proof. No job proves that a check's condition follows from its function's
precondition, so a check stricter than its contract would stop a call the
proof admits.

**`__FRAMAC__`, which Frama-C defines,** selects code no compiler build sees:
- **checked.h, bits.h:** the portable fallbacks. A GCC or Clang build uses
  the compiler's builtins unless `CANON_CHECKED_FORCE_FALLBACK` and
  `CANON_BITS_FORCE_FALLBACK` are set. An MSVC build takes checked.h's
  fallback, whose builtin test names only GCC and Clang, and bits.h's MSVC
  intrinsics at x64; at 32-bit x86, which lacks the 64-bit ones, bits.h's
  fallback too (VERIFY-179).
- **sizes.h:** `CANON_DEFAULT_ALIGN` is 16, as in a C99 build, because
  Frama-C does not support `_Alignof`. A C11 or later build uses
  `_Alignof(max_align_t)`, which is 16 on x86_64 and need not be elsewhere.
- **memory.h:** nothing: `mem_secure_zero` is the volatile loop in every
  build (until VERIFY-385, `memset_s` where the C library had it).
- **contract.h:** the default handler's body is a loop with no exit in place
  of its `fprintf`, `fflush` and `abort`, so that WP proves its
  `ensures \false` and `exits \false`.
- **priority_queue.h:** the queue instantiates `result__Bool_Error` from the
  same three macros a build's `CANON_RESULT(_Bool, Error)` expands to, with
  contracted prototypes of the type's ten functions placed before their
  definitions; it calls three of them. A `calls` clause names `algo_any_cmp`,
  any comparator that writes nothing (compare.h's 24 until VERIFY-427), and
  what the contracts say of the order is said to WP alone, by
  `CANON_WP_SAYS_`. Its function contracts are gated on
  `__FRAMAC__` too, which changes nothing for a compiler.
- **diag.h, stringbuf.h:** the three trusted declarations above.
- **lifetime.h:** one postcondition, at level 4 only.

**The standard and the compiler.** Frama-C's preprocessor is GCC at its
default standard, where the CMake builds are C99. Under Frama-C,
`__STDC_VERSION__` is C11 or later (sizes.h records it; Frama-C 25 with
GCC 13, the runner's version, gives 201710L), and `__GNUC__` is defined. A
branch on either that is not also gated on `__FRAMAC__` takes its C11 or
its GCC arm under Frama-C. The C11 arms reached are compile-time only:
`static_require` and vec.h's `VEC_ASSERT_TYPE` become `_Static_assert`.

**`-CC`** keeps the comments of macro bodies, so the annotations written
inside the macros reach Frama-C. The main jobs of vec_range, vec_fmt,
stack, array and hashmap use it, and so prove the macro-body contracts of
the macros their drivers instantiate (stack's instantiates vec, option and
result; array's, option and slice). The main jobs of slice, option,
result, borrow, deque and vec do not use it: those of option, result, deque
and vec prove the contracts their drivers state, and those of slice and
borrow the functions outside the macros. The -CC workflow proves the
macro-body contracts of these six families through drivers of its own, and
is the only proof of deque's, the borrowed slice's and the struct
instantiations'; and since VERIFY-369 of vec.h's three views (83 / 84) and
the priority queue's 17 typed functions (215 / 223), whose nine goals left
say that an element's bytes are valid or apart, and are in functions CBMC
checks; and since VERIFY-374 of `algo/`'s nine modules, a family each, their 21
generic functions and the 19 typed ones ("algo/" in the roadmap, at the end).
It runs on pushes to master that change its paths, and on
demand, not on pull requests. In `frama-c-vec` the vec macro's loop
annotations are stripped (VERIFY-039's block "Loop without annotations in
a macro body").

**Lifetime.** `frama-c-lifetime` runs `-DCANON_LIFETIME_DEBUG
-DCANON_LIFETIME_NO_ATOMICS`, lifetime.h's level 4, with no atomics. Levels
1 to 3 (C11 atomics, GCC builtins, MSVC intrinsics) are what most
lifetime-debug builds select, level 2 at C99 with GCC or Clang, and none is
proved; `lifetime-token-concurrency` tests levels 1 and 2, and CBMC
checks levels 1, 2 and 4 with one thread, for every value of the counter
(VERIFY-218). The other units
run without `CANON_LIFETIME_DEBUG`, so the containers' lifetime plumbing is
compiled out of them. A lifetime-debug build's `lt` fields and borrow
checks (CMake's `CANON_LIFETIME=debug`) are outside the proofs; the
`lifetime-debug` job tests them.

**Configuration macros no proof job sets:** `CANON_STRICT`,
`CANON_ARENA_DEBUG` (the arena's allocation statistics),
`CANON_NO_REGION_PARENT`, `CANON_RESULT_ANON_UNION`, and
`CANON_NO_GNU_EXTENSIONS`, which the CompCert job sets, and two of
`lifetime-token-concurrency`'s runs. The tests run with the first and with
`CANON_RESULT_ANON_UNION` in `1 · Build & test` (`options`, VERIFY-386).
Overridable bounds are proved at their defaults (in memory.h, region.h,
deque_impl.h, diag.h and sizes.h).

### Generic code: the instantiations proved

A macro-generated type is proved at the types its drivers instantiate:
- vec, deque, stack, vec_range and vec_fmt at `int`;
- array at `int` and 8, with a slice of `int`;
- slice and borrowed slice at `i32` (-CC);
- option at `int`, at `usize` within bitset, at `isize` within range, and
  at a struct through `DEFINE_OPTION_FUNCTIONS_AGGREGATE` (-CC's
  vec_struct);
- result at `int` with a test error type, and at `bool` with `Error`;
- the hash map with `u64` keys and `int` values, its option and result
  types, and `==` for the keys, with any hash function that writes nothing
  (since VERIFY-414);
- the priority queue's functions with elements of any size, and any comparator
  that writes nothing (since VERIFY-427);
- vec at a two-field struct of 16 bytes (-CC's vec_struct);
- vec's three views and the priority queue's typed functions at `int` (-CC's
  vec_slice and pq);
- `algo/`'s typed functions at `int`, map's from `int` to `int` and fold's with
  an `int` accumulator (-CC). Its generic functions take an element's size,
  and are proved for every size.

An instantiation at another type is not proved separately. The element's
size and alignment enter the goals, and an aggregate option uses another
macro.

### What a call that is refused leaves

A container's call can be refused: a push onto a full stack, a pop from an
empty one, an insertion past the end. Its contract says what the call returns
then, and that it changed nothing. The second part is said twice, for two
readers (VERIFY-405, VERIFY-407):

- as a frame, `assigns \nothing`, where the function's own code shows it. A
  reader sees it, and WP proves it. But where the function is *called*, WP takes
  what it may write in any of its cases, not what one case writes;
- as a result, `ensures unchanged: ...`. This a caller's proof can use.

| header | functions | what a refusal leaves as it was |
|--------|-----------|-----------|
| `vec_impl.h` | the pushes, pops, `insert`, `remove`, `append_array`, `extend`, `get`, `set`, the iterator's step | the length and the elements, or `*out` |
| `vec_range.h` | `extend_from_range` | the length and the elements |
| `stack.h` | the pushes and the pops | the length and the elements, or `*out` |
| `deque_impl.h` | the pushes and the pops at either end | the size, the end that the call moves, and the buffer or `*out` |
| `priority_queue.h` | the pushes, the pops and `remove_at`, and those that a type is given | the length and the elements' bytes |
| `pool.h` | the four that allocate | how many slots are in use |
| `range.h` | `range_skip` by nothing, or of an empty range | where it stands |
| `stringbuf.h` | the appends | the text: `failure_unchanged` when it does not fit, `unchanged` with nothing to append or no buffer |

`arena.h`'s allocations and the hashmap's `init`, `insert` and `remove` say it
of their own fields. `vmacros/vdrivers/callers_verify.h` has five callers that
fill a container, ask for more and go on; `7` proves them from the contracts
alone, in the family `callers`.

### What a call that works leaves

A proof says that a function does what its contract says, not that the contract
says enough. VERIFY-408 asked eighteen small callers, each of one thing that a
reader of a header takes for granted: what is pushed last is popped first; a bit
that was not named stays; a slot that the pool gives may be written. Eleven could
not be proved, for no contract said it. Since VERIFY-413 the contracts of ten of
them do, and since VERIFY-422 the eleventh's:

| header | what its contracts say of a call that works |
|--------|-----------|
| `queue.h` | first in, first out: `enqueue` puts an element behind the last and leaves the others where they are, `dequeue` gives the first, and each other moves up by one |
| `deque_impl.h` | a push at either end leaves the other elements as they were; and that a deque does not overlap its own buffer, nor `out` lie in it, is asked of the caller |
| `bitset.h` | `set`, `clear`, `toggle` and `assign` leave every other bit; what `is_disjoint` found; and which words `and` leaves, which bits `or` and `xor`, from what both bitsets held (VERIFY-422) |
| `pool.h` | a slot may be written, all of it |
| `arena.h` | where a block of `arena_try_alloc` lies, and that the arena keeps its buffer |
| `memory.h` | the bytes that `mem_set`, `mem_swap_buf` and the four that take a view leave; what `mem_is_all` and `mem_is_zero` found |
| `slice.h` | how much a typed view's `take` takes, and where the bytes of a view start |
| `stringbuf.h` | `append_n` takes a text that fits |
| `priority_queue.h` | `pop` and `peek` give the front element; no element comes before it, for a comparator that is an order; and no call loses an element or makes one up (VERIFY-427) |
| `vec_impl.h` | what `remove_option` leaves, as `remove` does |
| `borrow.h` | what `borrowed_str_from_cstr` views |

The eighteen are proved on every push, from the contracts alone, in 7's family
`callers`, beside the five of the refused calls. What a caller still cannot take
from a contract: how many bits `bitset_count` counted, that `bitset_set_all` sets
each, and which one `bitset_find_next` found, which CBMC checks; and that
`mem_secure_zero` leaves zeros, which it writes through a pointer to volatile,
whose contents WP does not follow.

### Machine models

The jobs of `proofs-core.yml`, `proofs-semantics.yml` and
`proofs-data.yml` pass no `-machdep` but in two cases, so Frama-C's default
applies: x86_64, little-endian, with 64-bit pointers and `long` and a
signed `char`. Two of them add a model, and are enforced to leave the same
unproved names as at x86_64:
- `frama-c-arena-32`: arena.h at `gcc_x86_32` (ILP32);
- `frama-c-win64`: memory.h and bits.h at `msvc_x86_64` (LLP64, 32-bit
  `long`).

**The core/ units at nine more models (VERIFY-060).** The ten units of
core/ and core/primitives/ are proved at each of these, by their x86_64
commands with the model added (`11 · Proofs: machine models`, run when
core/ or the models change). Since VERIFY-084 so is the order of compare.h's
comparators (`frama-c-compare-order`, below): 99 jobs; and since VERIFY-366 22
more, at SPARC LEON3 and TriCore, held since VERIFY-368 to pins of their own
class, ILP32 with a signed `char`: the ILP32 class's, and in arena, pool and
region the two goals that a signed `char` leaves open (below).

| class | models | pins |
|-------|--------|------|
| ILP32 | Cortex-M4, read with `-enums gcc-short-enums`; 32-bit Arm Linux; RV32 bare metal; big-endian 32-bit PowerPC Linux; Frama-C's `ppc_32`, big-endian | `tools/machdeps/pins/<unit>.ilp32.txt` |
| LP64 | RV64 bare metal, RV64 Linux, AArch64 Linux | `<unit>.lp64.txt` |
| LLP64 | Frama-C's `msvc_x86_64` | `<unit>.llp64.txt` |

All but Frama-C's two are generated from the targets' cross-compilers with
Frama-C's `make-machdep` and committed in `tools/machdeps/`
(`tools/machdeps/README.md` gives each one's compiler and flags). Each job
is enforced on its class's pins: the proved line and the unproved names.
At each class, each unit leaves x86_64's unproved goals or fewer:

- where `char` is unsigned, at every model here but `msvc_x86_64`, arena,
  pool and region prove the first part of `arena_alloc_zero`'s and
  `arena_alloc_aligned_zero`'s zeroing postcondition, which x86_64 leaves.
  The char probe (`9 · Probes`) changes `char`'s signedness alone, at
  x86_64 and at AArch64, and the two goals follow it both ways;
- at ILP32, pool also proves `pool_init`'s `ensures_part4`.

No goal x86_64 proves is unproved at a model. `tools/machdeps/check_pins.py`
(`8 · Records`) checks that each goal a model leaves unproved is one the
unit's x86_64 job pins, and so is argued where that one is.

**The units below Tier 1 at a 16-bit model ('18, VERIFY-191 to
VERIFY-197).** MSP430X's small memory model, `int`, `size_t` and pointers
of 16 bits, is generated from TI's MSP430-GCC, the compiler of the
`msp430` job, and committed with the others. Tier 1 refuses its `size_t`
by design, so the units proved there are those below Tier 1: core/'s
`checked.h`, `bits.h`, `compare.h` and its order, `slice.h` and
`lifetime.h`, and `error.h`, `option.h`'s and `result.h`'s drivers,
`borrow.h`, `diag.h` and the hashmap's driver, each by its x86_64 command
with the model added (`wp-msp430`, `10 · Machine models`, run weekly and
when what they read changes). Each is enforced on the pins of the 16-bit
class, `tools/machdeps/pins/<unit>.ip16.txt`, and leaves x86_64's or
ILP32's unproved goals or fewer: no goal they prove is unproved there. A
16-bit `int` gives fewer goals: a `u16` promotes to `unsigned int`, whose
arithmetic has no overflow to prove (`bits.h` two fewer, `checked.h`
seven, and the units that include them likewise). The model found one
gap, now closed: `diag_print`'s loop was proved at x86_64 only because
`size_t` and the fields of Frama-C's `FILE` had different types, and it
reads the depth once since VERIFY-195.

**The units of semantics/ and data/ at Cortex-M4 ('18, VERIFY-198 to
VERIFY-212).** The ILP32 model of '18's second part is Cortex-M4, read with
`-enums gcc-short-enums`, at which `11 · Proofs: machine models` proves
core/'s units. The sixteen units proved at x86_64 alone, `semantics/`'s
five and `data/`'s eleven, are proved there by their x86_64 commands with
the model added (`wp-cortex-m4`, `10 · Machine models`, run weekly and when
what they read changes). Each is enforced since VERIFY-212 on the pins of
the Cortex-M4 class, `tools/machdeps/pins/<unit>.cortex_m4.txt`, what `10`
#18 and #19 gave alike, and #17 too but for the bitset. At Cortex-M4 the
sixteen prove every goal their x86_64 jobs prove but one (VERIFY-198 to
VERIFY-201). `bitset_mask_of` computes
its shift count in 64 bits since VERIFY-201, which gives a 32-bit
`size_t` x86_64's goal; before, Z3 failed on the count reduced modulo
2^32. Part 3 of the preservation of `vec_int_extend_from_range`'s loop
invariant 5 stays unproved there: at Cortex-M4 `isize` is `int`, the
range's fields share WP's typed memory with the vector's items, and no
prover proves the goal in 120 s, as three annotations tried by
`tools/probes/verify-199/` did not change. The code is the same as at
x86_64, where Alt-Ergo proves it; the range is the function's own copy,
which the stores to the items cannot reach. `tools/machdeps/check_pins.py`
allows that goal alone, because VERIFY-212 argues it: every other goal a
Cortex-M4 pin leaves is one the unit's x86_64 job pins too.

What these proofs rest on, and what they do not show:
- **The model files are trusted.** A size or an alignment `make-machdep`
  got wrong would make a proof at that model wrong too. The files were
  generated from the compilers, reviewed against them, and committed;
  `10 · Machine models` regenerates each and fails if one differs
  (VERIFY-060, phases A to C).
- **Frama-C keeps the host's macros.** Its preprocessing defines the
  target's macros with the target's values and keeps the host's
  `__x86_64__` defined beside them at every model; at `msvc_x86_64` also
  `__GNUC__` and a `__SIZEOF_LONG__` of 8. No proved header tests an
  architecture, data-model or byte-order macro, so nothing proved depends
  on them.
- **`int32_t` is `int` under Frama-C at every model,** where the Cortex-M4
  and RV32 bare-metal compilers make it `long`: the same size and sign, so
  the same arithmetic, but not the same type compatibility (an `int32_t *`
  there is a `long *`), which the proofs do not see.
- **The default alignment is a C99 build's.** Under `__FRAMAC__` sizes.h
  gives `CANON_DEFAULT_ALIGN` its C99 value, 16, at every model (see "What
  the preprocessor gives Frama-C"). A C11 or later build uses
  `_Alignof(max_align_t)`, which is 8 for Cortex-M4 and 32-bit Arm Linux
  (and 16 at the other targets here): that value is not proved.
- **Byte order is not modelled.** WP's Typed and Typed+Cast memory models
  do not represent it, so the big-endian models prove what the
  little-endian ILP32 ones do; what they show is the ABI's other facts.
- **The mode.** The generated models are in Frama-C's GCC mode; its own
  x86_64 is not, nor its `ppc_32` (`clang`). Each unit's code, as Frama-C
  gives it to WP, is the same in both modes (checked by
  `10 · Machine models`).
- As at x86_64: the proofs do not cover the compiler, concurrency or
  atomics.

Tested, not proved:
- big-endian s390x, under qemu (`big-endian`);
- 64-bit PowerPC Linux, big-endian with the ELF V1 ABI and
  little-endian with ELF V2, under qemu (`ppc64`, VERIFY-264), and
  big-endian on the e5500, the RAD5545's core, under qemu's model of it,
  with GCC and glibc built for it (`e5500`, VERIFY-268);
- MicroBlaze Linux, big- and little-endian, under qemu's MicroBlaze
  configured as GCC's smallest, with GCC and glibc built for it
  (`microblaze`, VERIFY-269);
- LoongArch64 Linux, under qemu's `la464` (`loongarch64`, VERIFY-282);
- Qualcomm Hexagon Linux, with musl, under the `qemu-hexagon` of Qualcomm's
  cross toolchain 23.1.6, with its Clang (`hexagon`, VERIFY-293 to
  VERIFY-295, which reported the tests' results; enforced since
  VERIFY-296);
- 32-bit Arm Linux on ARM9 and ARM11 cores, the ARM926EJ-S (Armv5TEJ)
  and the ARM1136JF-S (Armv6), under qemu, with Ubuntu's armel GCC and
  glibc (`armel`, VERIFY-304), no machine model being generated from
  that compiler;
- the data/ and semantics/ units at any model but x86_64, and at i386
  (`build-32bit`) every unit but arena.h; AArch64 Linux (`build-arm64`),
  and 32-bit Arm Linux, with its data little- and big-endian, and
  big-endian 32-bit PowerPC Linux under qemu (`armhf`, VERIFY-112,
  `armeb`, VERIFY-121, and `big-endian-32`), and 32-bit Arm Linux on an
  Arm processor too (`armhf-native`, VERIFY-189) and built for Armv8-A's
  32-bit state (`armhf-v8`, VERIFY-202), are tested for all and
  proved for core/: the proofs do not represent the big-endian byte
  order, and the tests run in it.

Run under QEMU (`cortex-m`, VERIFY-089): the tests on Cortex-M0+,
Cortex-M4, since VERIFY-206 Cortex-M7, and since VERIFY-303 Armv8-M's
Cortex-M33 and Cortex-M55, in their Secure state, with newlib and
picolibc, each that does not pass pinned with the reason
(`tools/cortexm/pins.txt`). Run under the GDB simulator
(`msp430`, VERIFY-096): the tests below Tier 1 on MSP430X, at a 16-bit
`int`, at the small and large memory models, each that does not pass
pinned with the reason (`tools/msp430/pins.txt`, VERIFY-097). Run under
QEMU on bare-metal AArch64 (`aarch64`, VERIFY-099): the tests with
picolibc, compiled for Cortex-A78AE and Cortex-R82 and run on QEMU's
`max` CPU, each that does not pass pinned with the reason
(`tools/aarch64/pins.txt`). Run on QEMU's models of Cortex-R5F and
Cortex-R52 (`cortex-r`, VERIFY-113): the tests with picolibc, each that
does not pass pinned with the reason (`tools/cortexr/pins.txt`). Run under
QEMU on bare-metal RISC-V, 32-bit and 64-bit (`riscv`, VERIFY-211): the
tests with picolibc, the embedded job's flags, each that does not pass
pinned with the reason (`tools/riscv/pins.txt`); and with Gaisler's NCC
1.0.11 for NOEL-V, GCC 10.2.0 and newlib 3.3.0, fetched from Gaisler,
its SHA-256 pinned (`gaisler`, VERIFY-276, VERIFY-277), held to that
file's pins for it. Run under simavr on AVR
(`avr`, VERIFY-213): the tests below Tier 1 on an ATmega1284P, with Ubuntu
26.04's avr-gcc 14 at `-mdouble=64` and avr-libc 2.2, each that does not
pass pinned with the reason (`tools/avr/pins.txt`). Run under Node.js's
WASI on WebAssembly, `wasm32-wasi` (`wasm`, VERIFY-266): the tests with
Ubuntu's clang 18 and wasi-libc, each that does not pass pinned with the
reason (`tools/wasm/pins.txt`). Run on Synopsys's QEMU for ARC, built
from its source, at the ARCv2 EM and HS (`arc-qemu`, VERIFY-305 to
VERIFY-307): the tests with the `arc` job's GCC 13.3 and newlib 4.4, each
that does not pass pinned with the reason (`tools/arc/pins.txt`). Run on
Ubuntu's QEMU at TriCore 1.6.1 and 1.6.2, the AURIX TC2x's and TC3x's
cores (`tricore`, VERIFY-308 to VERIFY-310): the tests with the
community's GCC 13.4.1 and newlib 4.2.0, built from their sources, each
test's output and exit status read, and its files served from the
host's, through QEMU's GDB stub (VERIFY-309), each that does not pass
pinned with the reason (`tools/tricore/pins.txt`). Run
under GDB's V850 and RX simulators
(`renesas`, VERIFY-101, VERIFY-102): the tests on Renesas RH850, with
the FPU and without, and on the RX600, with the FPU, without it, and
without it with big-endian data, with GCC and newlib built from Ubuntu's
source packages, each that does not pass pinned with the reason
(`tools/renesas/pins.txt`). Run under GDB's PowerPC simulator (`powerpc`,
VERIFY-119): the tests on 32-bit PowerPC, big-endian, with the FPU and
without, with the same toolchain built for it, each that does not pass
pinned with the reason (the same file). Run under QEMU on SPARC LEON3
(`leon`, VERIFY-207), and under GDB's simulator on ERC32, SPARC V7 (the
same job, VERIFY-208): the tests with the same toolchain built for
`sparc-elf`, big-endian, with register windows and a trap on any
unaligned access, each that does not pass pinned with the reason
(`tools/leon/pins.txt`); and on LEON3 with Gaisler's BCC2 2.3.1, GCC
13.2.1 and newlib 4.4.0, fetched from Gaisler, its SHA-256 pinned
(`gaisler`, VERIFY-270, VERIFY-271), held to that file's pins for it.
Run under QEMU on MIPS (`mips`, VERIFY-209):
the tests on PIC32MX's M4K, little-endian, without an FPU, and on
Mongoose-V's R3000, MIPS I, big-endian, with one, with the same
toolchain built for `mips-elf`, through QEMU's semihosting, each that
does not pass pinned with the reason (`tools/mips/pins.txt`). Run under
QEMU on ESP8266's Xtensa core, the LX106 (`xtensa`, VERIFY-210): the
tests with Ubuntu's own GCC and picolibc for it, little-endian, without
register windows, an FPU or a divide instruction, through QEMU's
semihosting, each that does not pass pinned with the reason
(`tools/xtensa/pins.txt`).
Compiled, with nothing run
(`embedded`): the same two, and since VERIFY-205 Armv8-M's Cortex-M33 and
Cortex-M55 (run too since VERIFY-303), with newlib and picolibc, where enums are short
and `int32_t` is `long`; RV32 and RV64 with picolibc; and AVR, at a 16-bit
`size_t`, for the platform tiers. And (`arc`, VERIFY-106) ARC's ARCv2 EM
and HS and ARCompact ARC700, with GCC and newlib built from Ubuntu's
source packages, where plain `char` is unsigned. And (`dspic`, VERIFY-107)
the platform tiers for dsPIC and PIC24's core, with Microchip's XC-DSC,
fetched from Microchip, its SHA-256 pinned: measured at its run 1, and
enforced since VERIFY-108. And (`arm64_32`, VERIFY-280) watchOS's
arm64_32, AArch64 with 32-bit pointers, `long` and `size_t`, with Xcode
26.6's clang and watchOS SDK on GitHub's macOS 26 runner: measured at its
run 1, and enforced since VERIFY-281. And (`e200`, VERIFY-283) NXP's
PowerPC e200 cores with VLE, the e200z0 and the e200z4, with NXP's GCC
4.9.4 built from NXP's sources and patches, their SHA-256 pinned:
measured at its run 1, at VERIFY-284's and at VERIFY-285's, and
enforced since VERIFY-287, NXP's compiler's own failure on
`random_test.c` at `-O2` in VLE pinned. And (`c6000`, VERIFY-288) TI's
C6000 DSPs, the C66x, the C674x and the C64x+, with TI's own compiler,
`cl6x` 8.5.0.LTS, fetched from TI, its SHA-256 TI's: measured at its run
1, reported only, and at VERIFY-289's, which fixed the four tests it
rejected, in their code; enforced since VERIFY-290, its probe pinned.
And (`c29`, VERIFY-291) TI's C29x, the CPU of its C29 real-time
microcontrollers, at its three FPU settings, with TI's own compiler,
`c29clang` 2.2.2.LTS, built on Clang, fetched from TI, its SHA-256
TI's: measured at its run 1, reported only, and enforced since
VERIFY-292, its probe pinned and `lifetime_test.c`'s debug ids, whose
8-byte atomic the C29 has no lock-free form of, pinned to fail. And
(`cheri`, VERIFY-297) CHERI-RISC-V under its pure-capability ABI, every
pointer and `uintptr_t` a 128-bit capability, for CheriBSD, with CHERI
Clang in Cambridge's CHERI SDK image, pinned by its digest: measured at
its run 1, reported only; since VERIFY-298, which computes
`mem_get_alignment`'s and `ptr_test.c`'s masks on `usize`, enforced, its
probe pinned; and VERIFY-299 the four subtractions of addresses that its
run 2 found where CHERI Clang generates code. And (`cheri-run`,
VERIFY-300) the tests, linked for CheriABI, run in the image's CheriBSD
under QEMU-CHERI: VERIFY-301's run 2 ran them, 58 of 61 passing;
enforced since VERIFY-302, which taught the three others CheriABI's sizes
and keeps `ptr_align_up`'s and `ptr_align_down`'s capability there.

### The other builds, and what each is evidence for

| build | configuration | evidence for |
|-------|---------------|--------------|
| the proof jobs | as above | the contracts, in this configuration |
| `coverage` | GCC 14, Debug, `-DCANON_NO_REQUIRE` and both `FORCE_FALLBACK` flags | MC/DC of the proved paths (`docs/traceability.md`) |
| `gcc-analyzer` | GCC 14, Debug, each test as CMake compiles it, `-fanalyzer` added; since VERIFY-159 both `FORCE_FALLBACK` flags, the code the proofs are of | the paths GCC's analyzer finds within each file (NULL dereferenced, leaks, accesses out of bounds, values uninitialized), each listed (since VERIFY-156) and, in the repository, pinned by file and kind in `tools/analyzers/pins.txt` with the record that argues them, a difference failing the job (since VERIFY-159); none in the library's headers; no claim that it finds all |
| `msvc-analyze` | MSVC, Debug, as the Windows build, `/analyze` and `/analyze:WX-` added | what MSVC's code analysis finds, each listed (since VERIFY-157) and, in the repository, pinned by file and code as GCC's are (since VERIFY-159); none in the library's headers, two in a function one of its macros defines, which MSVC places at the test's line that expands it; no claim that it finds all |
| `clang-analyzer` | Clang 18, Debug, each test as CMake compiles it, both `FORCE_FALLBACK` flags, `clang --analyze` with every checker Clang enables by default for C, and since VERIFY-190 `-analyzer-opt-analyze-headers` | what Clang's static analyzer finds within each test's file: the library's code reached through the test's calls, and since VERIFY-190 each function of the headers the test includes, analyzed from its entry with its arguments unknown; each finding listed and, in the repository, pinned by file and checker as GCC's are (since VERIFY-160); none in the library's headers since VERIFY-163, whose change took away the one there, reached only if a contract's handler returned; no claim that it finds all |
| `compcert` | CompCert 3.18 on x86_64, `-fall -DCANON_NO_GNU_EXTENSIONS` and both `FORCE_FALLBACK` flags ("`compcert`'s flags" below); since VERIFY-144 also with none of the three, with `CANON_NO_GNU_EXTENSIONS` alone and with the two `FORCE_FALLBACK` flags alone, each test also preprocessed by ccomp under each and compared with its preprocessing without flags; `require` on | the portable C99 paths compile under CompCert, a verified compiler, and pass the tests; informational (`continue-on-error`) and on the upstream repository only, so a failure blocks nothing |
| `compcert-targets` | CompCert 3.18 built for `arm-linux`, `aarch64-linux`, `ppc-linux`, `x86_32-linux` and `rv64-linux` with Ubuntu's cross toolchains, the tests run under qemu-user (natively at x86), and since VERIFY-150 `aarch64-linux` also natively on GitHub's arm64 runner; and for `rv32-linux`, the tests compiled to objects with picolibc's headers; `compcert`'s flags, and at `arm-linux` `-U__REDIRECT -U__REDIRECT_NTH` | the same paths compile under CompCert at five more of its Linux targets and pass the tests there, 63 of 63, and 56 of 63 compile at a sixth, RISC-V 32, where picolibc's headers keep seven from it (six before VERIFY-174); each target held to its pin (VERIFY-115, VERIFY-311); at AArch64 on an Arm processor, 62 of 63, held since VERIFY-151: `diag_test` stops on CompCert 3.18's issue #614, which QEMU's user mode, leaving the stack pointer's alignment check out, runs; informational, as `compcert` |
| `compcert-bare` | CompCert 3.18 built for `arm-eabihf` and `arm-eabi` (Cortex-A9), `armv7r-eabihf` (Cortex-R5F; and since VERIFY-203 Cortex-R52, Armv8-R's 32-bit state, for which CompCert has no configuration: its Armv7-R code, built again with the R52's flags for GCC), `armv7m-eabihf` (Cortex-M7) and `armv6-eabihf` (ARM1176), with Ubuntu's `arm-none-eabi` GCC and picolibc; each test built by ccomp and run on QEMU's model of the core through semihosting; `compcert`'s flags, and `errno` through `canon_errno` | the same paths build under CompCert at five of its bare-metal Arm configurations and pass the tests there, on six cores, 57 of 63 at each, the six others kept by what the tests include (`<math.h>`, threads) or picolibc on bare metal does not give; each held to its pin (VERIFY-117), the Cortex-R52 since VERIFY-204, to what VERIFY-203's run measured; informational, as `compcert` |
| `compcert-ppc` | CompCert 3.18 built for `ppc-eabi`: 32-bit PowerPC, big-endian, the embedded ABI with the FPU, with the `powerpc` job's GCC 13.3 and newlib 4.4, built from Ubuntu's source packages; each test built by ccomp, linked as `powerpc` links its tests at `ppc`, and run under psim, GDB's PowerPC simulator; `compcert`'s flags | the same paths build under CompCert on bare-metal PowerPC and pass the tests there: 58 of 63 run, held to that (VERIFY-120, VERIFY-311, VERIFY-317), each other named with its reason, newlib's `__func__` undone for ccomp by a header given with `-include`; informational, as `compcert` |
| `compcert-armeb` | CompCert 3.18 built for `armeb-linux`: Armv7-A, its data big-endian, the hard-float ABI, with the `armeb` job's GCC 13.3 and glibc 2.39, built from Ubuntu's source packages; each test compiled by ccomp and run under qemu-user in that toolchain's sysroot; `compcert`'s flags | the same paths compile under CompCert on big-endian 32-bit Arm Linux and pass the tests there: 63 of 63 run, held to that (VERIFY-122, VERIFY-311, VERIFY-317); informational, as `compcert` |
| `compcert-macos` | CompCert 3.18 built for `aarch64-macos` on `macos-latest` (Apple silicon) and for `x86_64-macos` on `macos-15-intel`, each on its runner, Apple's cc preprocessing, assembling and linking; OCaml and opam from Homebrew; each test compiled by ccomp and run natively; `compcert`'s flags, and a header of the job's own given first (`architectures.md` says why) | the same paths compile under CompCert on macOS and pass the tests there, Apple Clang's run on the same runners the baseline: 62 of 63 at each, held to that (VERIFY-125, VERIFY-311, VERIFY-317), `lifetime_token_test` needing POSIX barriers, which macOS does not have; at `aarch64-macos` under 3.18, 42 of 63 (43 until VERIFY-384), held since VERIFY-149, 20 tests stopping on a bus error, CompCert 3.18's AArch64 prelude storing through a stack pointer 8 mod 16 (its issue #614, fixed on master by #617 after the release, VERIFY-148), a step reading each function's prelude in ccomp's assembly there and at `aarch64-linux`; informational, as `compcert` |
| `compcert-cygwin` | CompCert 3.18 (since VERIFY-153) built for `x86_64-cygwin` under Cygwin on `windows-latest`, Cygwin's GCC preprocessing, assembling and linking; Cygwin's OCaml, opam 2.6.1 built from its release, Coq at 8.16.1 (pinned since VERIFY-154: Rocq 9.2.0's own build fails under Cygwin) and the rest from opam; each test compiled by ccomp and run natively; `compcert`'s flags, and a header of the job's own given first (`architectures.md` says why) | the same paths compile under CompCert on Windows under Cygwin and pass the tests there, Cygwin's GCC's run (`cygwin`, `ci.yml`) the baseline: 63 of 63, held to that (VERIFY-132, VERIFY-311, VERIFY-317); informational, as `compcert` |
| `compcert-bsd` | CompCert 3.18 (since VERIFY-155) built for `x86_64-bsd` and, since VERIFY-138, for `x86_32-bsd` on 64-bit FreeBSD's 32-bit libraries, in FreeBSD 15.1, FreeBSD's own image under QEMU and KVM on `ubuntu-24.04`, FreeBSD's cc preprocessing, assembling and linking; opam, GMP, pkgconf and bash from FreeBSD's packages, OCaml, Coq and the rest from opam; each test compiled by ccomp and run in FreeBSD; `compcert`'s flags, a header of the job's own given first (`architectures.md` says why), and `-lpthread` for a test that includes `<pthread.h>` | whether the same paths compile under CompCert on FreeBSD and pass the tests there, FreeBSD's Clang's run (`freebsd`, `ci.yml`, at `-m32` for `x86_32-bsd`) the baseline: 63 of 63 at each, held to that (VERIFY-137, VERIFY-139, VERIFY-311, VERIFY-317); at `x86_64-bsd`, since VERIFY-145, also with none of the three flags, with `CANON_NO_GNU_EXTENSIONS` alone and with the two `FORCE_FALLBACK` flags alone, each test's preprocessing by ccomp compared: 63 of 63 with the two `FORCE_FALLBACK` flags, 23 of 63 without them, held to that since VERIFY-146; informational, as `compcert` |
| `build` (GCC, Clang, MSVC), sanitizers, `fuzzing`, `valgrind`, `mingw`, `clang-cl`, `cygwin`, `freebsd`, `win32`, `win-arm64` | compiler defaults, `require` on | the shipped configurations, on the tests and fuzz inputs. GCC and Clang run checked.h's and bits.h's builtins, not the proved paths; MSVC runs checked.h's fallback and, at x64, bits.h's intrinsics but popcount's fallback (VERIFY-182); at Win32 (`win32`, VERIFY-179) and ARM64 (`win-arm64`, VERIFY-265), bits.h's fallback, the proved paths. What UndefinedBehaviorSanitizer finds ends the program, and so fails the test, since VERIFY-331: until then it was printed and the test passed. A canary holds it |
| `tcc` | TinyCC 0.9.27, Ubuntu's tcc, on x86-64 Linux: C99, no `__GNUC__`, no optimiser; Release and Debug, each also at `CANON_LIFETIME=debug`; `require` on | the tests compiled by a compiler of its own and run, on the proved paths without a flag: checked.h's and bits.h's fallbacks, and at `CANON_LIFETIME=debug` lifetime.h's level 4, the plain counter; tcc compiles a `static inline` function only where it is called, so of each header it checks the functions the tests call; fails the push (since VERIFY-263) |
| `build-32bit`, `freebsd`'s `-m32` legs, `win32`, `musl`, `build-arm64`, `armhf`, `armhf-native`, `armhf-v8`, `armel`, `armeb`, `big-endian`, `big-endian-32`, `ppc64`, `e5500`, `microblaze`, `loongarch64`, `hexagon` | i386, on Linux and on FreeBSD's 32-bit libraries (VERIFY-137), Windows' 32-bit ABI with MSVC (VERIFY-179), Alpine's musl, AArch64, 32-bit Arm on GitHub's Arm processor (`armhf-native`, VERIFY-189), 32-bit Arm built for Armv8-A under qemu's `max` CPU (`armhf-v8`, VERIFY-202), 32-bit Arm on ARM9 and ARM11 cores under qemu, Ubuntu's armel GCC and glibc (`armel`, VERIFY-304), and under qemu 32-bit Arm, its data little- and big-endian (`armeb`: GCC 13.3 and glibc 2.39 built from Ubuntu's source packages, VERIFY-121), s390x, 32-bit PowerPC, on the PowerPC 750, the RAD750's core (VERIFY-267), and 64-bit PowerPC big-endian with the ELF V1 ABI and little-endian with ELF V2 (`ppc64`, VERIFY-264), and big-endian on the e5500, the RAD5545's core (`e5500`: GCC 13.3.0 and glibc 2.39 built for it from Ubuntu's source packages, VERIFY-268), and MicroBlaze, big- and little-endian, on QEMU's MicroBlaze configured as GCC's smallest (`microblaze`: GCC 13.3.0 and glibc 2.39 built from Ubuntu's source packages, VERIFY-269), and LoongArch64, LP64D, on QEMU's `la464` (`loongarch64`: Ubuntu's cross GCC 13.3 and glibc 2.39, VERIFY-282) | the tests on those platforms |
| `cortex-m` | Cortex-M0+, Cortex-M4, Cortex-M7 (since VERIFY-206), Cortex-M33 and Cortex-M55 (since VERIFY-303) under QEMU: Ubuntu's GCC 13.2 with newlib and picolibc, the Arm GNU Toolchain's GCC 15.3 with newlib; CMake's four build types | the tests on those cores; each that does not pass pinned with the reason |
| `msp430` | MSP430X under the GDB simulator: TI's GCC 9.3.1 with its newlib; the small and large memory models; CMake's four build types | the tests below Tier 1 at a 16-bit `int`, and 16- and 20-bit `size_t`s; each that does not pass pinned with the reason |
| `aarch64` | bare-metal AArch64 under QEMU: Ubuntu's GCC 13.3 with picolibc, compiled for Cortex-A78AE and Cortex-R82 and run on QEMU's `max` CPU (QEMU models neither core); CMake's four build types | the tests with no operating system, of the code GCC generates for each core; each that does not pass pinned with the reason |
| `cortex-r` | bare-metal Cortex-R5F and Cortex-R52 on QEMU 8.2's models of both, on its empty machine: Ubuntu's GCC 13.2 with picolibc, Thumb-2 and the hard-float ABI; CMake's four build types | the tests with no operating system on Arm's 32-bit real-time cores, Armv7-R and Armv8-R AArch32, the R52's at EL2; each that does not pass pinned with the reason (`tools/cortexr/pins.txt`, VERIFY-113) |
| `riscv` | bare-metal RISC-V 32 and 64 (RV32IMAC, RV64IMAC) on QEMU 8.2's `virt` machine: Ubuntu's GCC 13.2 with picolibc, the `embedded` job's flags; CMake's four build types | the tests with no operating system at both widths of RISC-V, soft float, plain `char` unsigned, a 16-byte `long double`, each binary checked to be RISC-V of the core's width with the soft-float ABI; each that does not pass pinned with the reason (`tools/riscv/pins.txt`, VERIFY-211) |
| `avr` | AVR's ATmega1284P under simavr 1.6: Ubuntu 26.04's avr-gcc 14.3 at `-mdouble=64` with avr-libc 2.2.1, on the `ubuntu-26.04` runner; stdout and the exit status through `tools/avr/support.c`, on USART0 (VERIFY-213); CMake's four build types | the tests below Tier 1 on an 8-bit core, at a 16-bit `int`, pointers and `size_t`, a 64-bit `double` in software (GCC's libf7) and the constants in RAM, each binary checked to be AVR's `avr51`, compiled with the MCU's flags; each that does not pass pinned with the reason (`tools/avr/pins.txt`) |
| `wasm` | WebAssembly, `wasm32-wasi`: Ubuntu's clang 18 with wasi-libc and clang's WebAssembly runtime library, wasi-libc's headers alone; each test run by Ubuntu's Node.js 18 through its WASI, preview1 (`tools/wasm/run.mjs`), the directory it runs in its root (VERIFY-266); CMake's four build types | the tests at 32-bit pointers, `long` and `size_t`, with a 16-byte `long double` in software and no threads, signals, `setjmp` or temporary files, each binary checked to be WebAssembly and each file of its test compiled for `wasm32-wasi` with wasi-libc's headers alone; each that does not pass pinned with the reason (`tools/wasm/pins.txt`) |
| `renesas` | RH850 and RX under GDB's V850 and RX simulators: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages; RH850 under Renesas' RH850 ABI, with the FPU and without; the RX600 with `-m64bit-doubles`, with the FPU (and so finite math), without it, and without it with big-endian data, those two linked with the libraries built without the FPU (VERIFY-111); CMake's four build types, RX's Debug without `-g` | the tests where an 8-byte object is aligned to 4, with plain `char` signed (RH850) and unsigned (RX), on big-endian data with no operating system (RX); that the binaries without the FPU hold none of its instructions, and their libraries none, where GCC's own hold some; each that does not pass pinned with the reason |
| `leon` | SPARC LEON3 under QEMU's `leon3_generic`, and ERC32 under GDB's simulator of it, SIS: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages for `sparc-elf`, `-mcpu=leon3` and `-mcpu=v7`; a start file, system calls and linker scripts of its own (VERIFY-207, VERIFY-208); CMake's four build types | the tests on big-endian SPARC V8 and V7 with no operating system, its register windows and its traps on unaligned access, plain `char` signed, each binary checked to be 32-bit big-endian SPARC; each that does not pass pinned with the reason |
| `gaisler` | Gaisler's own toolchains, fetched from Gaisler, their SHA-256 pinned: BCC2 2.3.1 (GCC 13.2.1, newlib 4.4.0) for LEON, and NCC 1.0.11 (GCC 10.2.0, newlib 3.3.0) for NOEL-V, probed, report only (VERIFY-270); the LEON3 tests with BCC2 under QEMU's `leon3_generic`, with the `leon` job's start file, system calls and linker script, `-mcpu=leon3` (VERIFY-271), and in BCC2's own board support package, as pinned (VERIFY-274, VERIFY-275); the RISC-V tests with NCC on QEMU's `virt` machine, at the `riscv` job's cores and flags, with `tools/riscv/`'s start file, system calls and linker scripts, as pinned (VERIFY-276, VERIFY-277); CMake's four build types | the tests with the LEON vendor's compiler and C library, each binary checked as at `leon`, and with NOEL-V's vendor's, each checked as at `riscv`; each that does not pass pinned with the reason, BCC2's lines of `tools/leon/pins.txt` and NCC's of `tools/riscv/pins.txt` |
| `mips` | MIPS under QEMU's `malta`: PIC32MX's M4K on a 4KEm and Mongoose-V's R3000 on a 24Kf; GCC 13.3 and newlib 4.4 built from Ubuntu's source packages for `mips-elf`, `-march=m4k -EL -msoft-float` and `-march=r3000 -EB`; a start file, system calls through QEMU's semihosting (UHI) and a linker script of its own (VERIFY-209); CMake's four build types | the tests on MIPS32 release 2, little-endian, with soft float, and on MIPS I, big-endian, with the FPU, with no operating system, an exception (an unaligned access among them) ending a run, plain `char` signed, each binary checked to be 32-bit MIPS of the core's byte order and instruction set; each that does not pass pinned with the reason |
| `xtensa` | ESP8266's LX106 under QEMU's `sim` machine: Ubuntu's GCC 13.2 and picolibc 1.8.6 for `xtensa-lx106-elf`, with the 24 routines its libgcc lacks built from GCC 13.3's own `lib1funcs.S` and `tools/xtensa/libgcc.c`; a start file, system calls through QEMU's semihosting (SIMCALL) and a linker script of its own (VERIFY-210); CMake's four build types | the tests on Xtensa's CALL0 ABI, little-endian, with soft float and no divide instruction, with no operating system, an exception (an unaligned access among them) ending a run, plain `char` unsigned, each binary checked to be 32-bit little-endian Xtensa; each that does not pass pinned with the reason |
| `powerpc` | 32-bit PowerPC under psim, GDB's PowerPC simulator: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages, with the FPU and without; a start file of its own and the linker's script with each section of data ending on a word, for psim (VERIFY-119); CMake's four build types | the tests on big-endian data with no operating system, an 8-byte object aligned to 8, plain `char` unsigned, at either floating-point ABI, each binary checked to be of the variant's; each that does not pass pinned with the reason |
| `c-standards` | C11, C17 and C23 with GCC 14 and Clang, Debug, sanitizers on | the tests at those standards, where the C11 arms are compiled (`_Alignof(max_align_t)`, `_Static_assert`) |
| `21 · C++` (`cpp.yml`) | the tests compiled as C++17, C++20 and C++23 at the C builds' warnings: GCC 13.3, GCC 14 and Clang 18 on Linux, Release, and Debug with sanitizers (`linux`); Ubuntu's GCC 13.2 for the `cortex-m` job's five cores under QEMU, with newlib and picolibc, C++17 and C++23, CMake's four build types, `-fno-exceptions -fno-rtti -nostdlib++` (`cortex-m`); Apple Clang, as on Linux (`macos`), and MSYS2's GCC at C++17 and C++23 (`mingw`), since VERIFY-336; MSVC at x64 and ARM64, C++20 and its latest, and at C++17 `test/cpp/`'s tests alone (`msvc`), since VERIFY-338 | that a C++ program can include each public header, before and after the C++ standard library, and gets from it on the tests' inputs what a C program does; that a C and a C++ file of one program give the types one layout, pass them by value both ways and share one contract handler; that a container and a Result refuse a type whose copies are not bytes; that each header compiles alone, and those a build without a C library can use, 77 of 88, call only what they call as C (`headers`). The proofs are of the C reading: where C++ reads another word, those `core/primitives/types.h` lists ("C++"), `result_impl.h`'s two constructors, `diag_init`, `RANGE_FOR`, `ALIGN_OF` and `static_require`, these tests are the evidence |
| `22 · CodeQL` (`codeql.yml`) | CodeQL 2.27.7, pinned by SHA-256: `cpp`, each test as CMake compiles it with GCC 13.3 in Debug, the queries of `security-and-quality`; `cpp-portable`, the same with both `FORCE_FALLBACK` flags and `CANON_LIFETIME=debug`; `actions`, the workflows; `python`, the scripts, the queries of `security-extended` | what CodeQL's queries find in the library and its tests, in the workflows and in the scripts, each listed (since VERIFY-350) and pinned by file and query in `tools/codeql/pins.txt` with the record that argues it, a difference failing the job (since VERIFY-353; `cpp-portable` since VERIFY-355); none in the library is a defect; the ACSL annotations its query for commented-out code takes for code are counted apart; each job's canary, a known defect, says whether the queries ran; no claim that it finds all |
| `23 · Mutation tests` (`mutation.yml`), by hand before a release | TinyCC and GCC 13.3, on x86-64 Linux: one small wrong change at a time in each header, and its own tests built and run with it in up to five builds (`tools/mutation/`, VERIFY-419) | whether a test fails where the code is wrong, which coverage does not say; each change that none notices is explained in `tools/mutation/left.txt` |
| `20 · ThreadX` (`threadx.yml`) | Canon-C's adapter, `integrations/threadx/canon_threadx.h`, and the guide's two examples, with Eclipse ThreadX v6.5.2.202603's own code, fetched at its tag's commit and checked file by file: on ThreadX's Linux port at x86-64 and i386; under QEMU on its ports for the Cortex-M0, M4, M7, M33 and M55, the Cortex-R5 and R52, and 32-bit and 64-bit RISC-V; on its ports for several cores, Linux's and the Cortex-A9's; and on its Windows ports with Visual C++ | that the adapter does on ThreadX what its guide says (`docs/threadx/README.md`): each status becomes the `Error` named there, a call ThreadX refuses reaches the contract handler, a failed check stops its own thread or, outside one, everything, and an arena fits its byte pool (VERIFY-320 to VERIFY-327, VERIFY-341, VERIFY-343, VERIFY-345); and what the static analyzers find in it, MISRA C:2012's addon among them (VERIFY-332). No proof covers it |
| `embedded` | Cortex-M, RV32, RV64 and AVR, bare metal | that the headers and tests compile there; nothing runs |
| `arc` | ARCv2 EM (`em4`), ARCv2 HS (`hs38`) and ARCompact ARC700, bare metal: GCC 13.3 and newlib 4.4 built from Ubuntu's source packages | that the headers and tests compile there; this job runs nothing, since neither GDB nor QEMU simulates ARC |
| `arc-qemu` | ARCv2 EM (`em4`) and HS (`hs38`), bare metal: the `arc` job's toolchain, on Synopsys's QEMU for ARC, built from its source (VERIFY-305) | the tests at the four build types, through semihosting with newlib's nSIM system calls and `tools/arc/exit.c`'s exit, after a probe that QEMU carries a program's output and exit status and that a halt counts as one (VERIFY-306): held to `tools/arc/pins.txt` since VERIFY-307, 60 of 63 passing at each |
| `tricore` | TriCore 1.6.1 (`tc161`, `-mcpu=tc27xx`) and 1.6.2 (`tc162`, `-mcpu=tc39xx`), the AURIX TC2x's and TC3x's cores, bare metal: the community's GCC 13.4.1, binutils 2.40.50 and newlib 4.2.0 with libgloss's libos, built from the three commits its tag 13.4.1 pins (`tools/tricore/build-toolchain.sh`), on Ubuntu's QEMU 8.2's `tricore_testboard` (VERIFY-308) | the tests at the four build types, each test's output and exit status read from its memory through QEMU's GDB stub, its files served from the host's there (VERIFY-309), a trap ending it as one, never as a pass (`tools/tricore/tricore.py`), after a probe that the stub carries a program's output, exit status and files, and two controls, `abort()` and a trap: held to `tools/tricore/pins.txt` since VERIFY-310, 62 of 63 passing at each core and build type |
| `dspic` | XC-DSC's virtual devices `generic-16dsp` and `generic-16bit`, dsPIC's and PIC24's core: Microchip's XC-DSC 4.00, fetched from Microchip, its SHA-256 pinned | the platform tiers at a 16-bit `size_t`, as at AVR, and the compiler's version, devices, type sizes and optimization levels as pinned (`tools/dspic/probe.pinned`); measured at VERIFY-107's run 1, enforced since VERIFY-108 |
| `arm64_32` | watchOS's arm64_32, the Apple Watch's AArch64 with 32-bit pointers, `long` and `size_t`: Xcode 26.6's clang and watchOS 26.5 SDK, on `macos-26` | that the headers and tests compile there, and what the toolchain is and its types as pinned (`tools/arm64_32/probe.pinned`); nothing runs, since only a watch runs arm64_32 code; measured at VERIFY-280's run 1, enforced since VERIFY-281 |
| `e200` | NXP's PowerPC e200 with VLE, bare metal: the e200z0, and the e200z4 in VLE and in Book E's encoding, each without and with its floating-point unit: NXP's GCC 4.9.4 (`powerpc-eabivle`), binutils 2.28 and newlib 2.2.0, built from the projects' releases, their SHA-256 NXP's copies', and NXP's patches, each file's SHA-256 pinned (`tools/e200/`) | that the headers and tests compile there, and what the compiler is and its types (`tools/e200/probe.sh`); nothing runs, since no emulator runs VLE code; measured at VERIFY-283's run 1, 92 of the 229 units, at VERIFY-284's, 222, and at VERIFY-285's, 229, 228 at `-O2` in VLE; enforced since VERIFY-287, the probe as pinned and `random_test.c`'s three failures at `-O2` in VLE as NXP's compiler's (`tools/e200/compile.pinned`) |
| `c6000` | TI's C6000 DSPs, bare metal: the C66x, the C674x and the C64x+, little-endian, and the C66x big-endian: TI's C6000 compiler, `cl6x`, of its Code Generation Tools 8.5.0.LTS, fetched from TI, its SHA-256 TI's (`tools/c6000/`) | that the headers and tests compile there with a compiler that is not GCC, and what the compiler is and its types (`tools/c6000/probe.sh`); nothing runs, since no emulator runs C6000 code; measured at VERIFY-288's run 1 and VERIFY-289's run 2, reported only; enforced since VERIFY-290, the probe as pinned (`tools/c6000/probe.pinned`) |
| `c29` | TI's C29x, bare metal: `-mcpu=c29.c0` at the FPU settings f32, f64 and none: TI's C29 compiler, `c29clang`, of its Code Generation Tools 2.2.2.LTS, built on Clang, fetched from TI, its SHA-256 TI's (`tools/c29/`) | that the headers and tests compile there, at a target with no lock-free atomic, and what the compiler is and its types (`tools/c29/probe.sh`); nothing runs, since no emulator runs C29 code; measured at VERIFY-291's run 1, reported only; enforced since VERIFY-292, the probe as pinned (`tools/c29/probe.pinned`) and `lifetime_test.c`'s nine compiles pinned to fail (`tools/c29/compile.pinned`) |
| `cheri` | CHERI-RISC-V under its pure-capability ABI, CheriABI, for CheriBSD: CHERI Clang, in Cambridge's CHERI SDK image, `ctsrd/cheribsd-sdk-qemu-riscv64-purecap`, build 397, pinned by its digest, at `-march=rv64gcxcheri -mabi=l64pc128d`, as is and with `-Wcheri` (`tools/cheri/`) | how far the headers and tests compile where every pointer, and `uintptr_t`, is a capability and `size_t` is not (`docs/implementation-defined.md`, sections 3 and 4), and what the compiler is and its types (`tools/cheri/probe.sh`); nothing linked or run; reported only at VERIFY-297's run 1, enforced since VERIFY-298, the probe pinned (`tools/cheri/probe.pinned`); the addresses that run 2 found subtracted as `uintptr_t`, on `usize` since VERIFY-299 |
| `cheri-run` | the same image and compiler; the tests built by CMake on the runner through `tools/cheri/cc-docker`, CHERI Clang in the container as root, linked with LLD, and run in the image's CheriBSD under QEMU-CHERI, booted with the QEMU command `cheribuild.py run-riscv64-purecap --pretend` prints (`tools/cheri/vm.py`, `run-tests.sh`, `run-in-vm.sh`) | what compiles for CheriABI and still faults there, where a pointer made from an address has no tag: each test's status, each passing; enforced since VERIFY-302, reported only at VERIFY-300's and VERIFY-301's runs |
| `examples` (`17 · README examples`) | the README's Usage, its `my_types.h` and `main.c` as shown, built with the runner's GCC and Clang at `-std=c99 -Wall -Wextra -Wpedantic -Werror` and run, and since VERIFY-335 its `main.cpp` at `-std=c++17`; each example's "WITH Canon-C" block compiled in its scaffold (`tools/readme/`), at `-O0` and `-O2`; each SAFE block of `CHEATSHEET.md` compiled in its scaffold (`tools/cheatsheet/`), with the headers its entry names, at `-O0` and `-O2`; and since VERIFY-387 each block of code in the headers' comments, 302 in 82 headers, built with its setup (`tools/header_examples/`) and run | that Usage builds and does what its text says, and that each example's code compiles as the README shows it, with what it includes: since VERIFY-109, which found four that did not include what they used; that each cheatsheet form compiles as shown, with the headers its entry names, and that the table's links reach entries: since VERIFY-318, which found two entries that named none of the headers their SAFE blocks use, and a block Clang refuses at C99 with `-Wpedantic`, now built as C11, as its note says; and since VERIFY-352 that its table by need, "What do you need?", names every public header, each at its path, with names the header has, and that each case it sends to is there; that each example in a header compiles and gives what the header says it gives: since VERIFY-387, which found one that did not compile and five that gave no value |
| `finite-math` | the runner's GCC 13.3 and Clang 18.1: each public header compiled alone at `-std=c99 -Wall -Wextra -Wpedantic -Werror`, under `-ffinite-math-only`, `-ffast-math` and `-Ofast`, with and without `CANON_ALLOW_FINITE_MATH` | that `compare.h` and `random.h`, whose NaN and infinity checks finite math folds away, refuse it with their `#error`, as does every header that includes them, and that the macro lets every header build (VERIFY-110) |
| `freestanding` | the runner's GCC 13.3 and Clang 18.1, at x86-64 and i386: each public header compiled alone with `-ffreestanding`, the compiler's own headers alone and `CANON_FREESTANDING`, at `-std=c99 -Wall -Wextra -Wpedantic -Werror`; each that compiles, every function of its unit kept, at `-O0` and `-O2`; each other compiled hosted; and `contract.h`'s stop, run | which headers a build without a C library can use, 77 of 88 (38 at VERIFY-177), and that they call nothing but `memcpy`, `memmove`, `memset`, `memcmp`, `strlen` and the compiler's helpers pinned; which C library header refuses each other, or its own `#error`, and what its code calls of the C library; that a failed contract stops at `__builtin_trap()`, or in a loop, with no handler or after one that returns (VERIFY-177, VERIFY-178, `tools/freestanding/pins.txt`) |
| `lifetime-debug`, `lifetime-token-concurrency` | `CANON_LIFETIME_DEBUG`; the atomic levels, with ThreadSanitizer | the lifetime plumbing and the token generation, by tests |

### Call-order rules (Aorai)

A contract speaks of one call. Some of the library's rules are about the
order of calls, and its documentation states them where no contract can.
Three are written as automata for Frama-C's Aorai (`tools/aorai/`,
VERIFY-085):

| rule | stated in |
|------|-----------|
| an iteration does not go on after the map changed | `data/hashmap/hashmap.h` |
| a view is not read after `stringbuf_close`, until the buffer is initialised again and a view taken from it | `data/stringbuf.h` |
| the same of `bitset_close` | `data/bitset.h` |

Aorai instruments a program with an automaton, and Eva says whether the
program keeps the rule. The job `aorai` of `14 · Eva` checks the three
programs of `tools/eva/programs/` that use the rules' functions, and eight
of `tools/aorai/programs/`, each written to keep one rule or to break it in
one way: 11 cases, of which six keep their rule and five break it, each
at the call it marks refused and nowhere else. A case not as
`tools/aorai/aorai.py`'s `CASES` says fails the job. The job also compiles
and runs the eight programs, then with `CANON_LIFETIME_DEBUG`: built so, a
program that breaks a views rule stops at the read; no run-time check sees
the iteration rule.

What it does not claim:

- **Objects.** An automaton knows calls, not objects: it reads a program's
  maps as one map, its iterators as one, its buffers and its views as one.
  For a program that keeps one of each at a time it is the rule;
  `tools/aorai/README.md` gives the cases where it is not.
- **Every program.** The rules are checked of these programs. A program of
  your own needs Aorai and Eva run on it, as `docs/using-eva.md` runs Eva.
- **`core/region.h`.** Aorai stops at a call through a function pointer
  without a `calls` clause, which `region_end`'s hooks are; no rule of
  region.h is written.
- **WP.** WP is not part of the check. VERIFY-085's probe measured it: on
  the hashmap programs, which pass a `u64[64]` as 512 bytes, `bytes_from`'s
  precondition is false in WP's typed model, and WP, which takes a call's
  precondition as a hypothesis after the call, proves anything after it.
  With the buffer declared as bytes, WP leaves unproved the call the rule
  refuses, as Eva refutes it, and proves Aorai's other properties but one:
  a call the rule allows, in a loop whose invariants Aorai writes of the
  state alone. A WP check would need the programs annotated.

### Cross-cutting rules (MetAcsl)

A contract speaks of one function. Some of the library's rules speak of
all of them, and its documentation states them where no contract can. Two
are written as meta-properties for Frama-C's MetAcsl (`tools/metacsl/`,
VERIFY-086), which writes a rule as a check at each point of each
function where it must hold:

| rule | checked at | stated in |
|------|------------|-----------|
| the contract handler, the library's only global mutable object, is written by `contract_set_handler` alone | each write of every other function, and each of their returns | `core/primitives/contract.h` |
| `malloc`, `calloc`, `realloc` and `free` are called by `mem_alloc` and `mem_free` alone, and those wrappers by `mem_alloc_array_checked` and vec's heap constructor and destructor alone | each call | the README's note on `malloc` / `free`; `data/vec/vec.h` |

`tools/metacsl/README.md` gives each rule's meta-properties and checks.

`15 · MetAcsl` runs MetAcsl on each of the 28 proof units, and WP proves
the checks at the unit's model: 3446 checks, all but 103 proved. Each of
the 103 is in a function that `tools/metacsl/pins.txt` names, with why. A
function not proved and not pinned, or pinned and proved, fails the
workflow, as does a unit whose run gives no result.

What it does not claim:

- **Calls through a pointer the caller passed.** WP cannot know what the
  function pointed to does, and 102 of the pinned functions call one:
  `region_end` the cleanup hooks registered on the region, which may be
  `free`; option's and result's combinators and vec_fmt's
  `vec_<T>_to_stringbuf_cb` the function they are given, which may call
  `contract_set_handler`. The library's own code passes neither; yours
  may. At such a call, MetAcsl's check of writes takes the callee to
  write nothing.
- **fill in the vec unit.** That unit is preprocessed without `-CC`, and
  the loop of `vec_<T>_fill`, inside vec's macro, loses its annotations
  there: WP cannot bound what the loop writes, and does not prove that
  fill keeps the handler. The stack unit, preprocessed with `-CC`, proves
  it.
- **Every function of the library.** The rules are checked of the 28
  units, at the types each instantiates, in the proof configuration
  (`-DCANON_NO_REQUIRE -DNDEBUG`). `util/str/` and `data/convenience/`,
  which allocate, are not proof units.
- **A broken rule, before VERIFY-250.** No unit breaks a rule. Since
  VERIFY-250, two programs do, on purpose (`tools/metacsl/breakers/`): a
  write of the handler, its setter called, `malloc` and `free` called, and
  `mem_alloc` and `mem_free` called where the rules forbid them. WP left
  each break unproved. But the script knew a rule's check by the names its
  text gives, and MetAcsl writes the check at a break without them: three
  of the five were not counted, and a break in a unit would have passed
  the same way (none does: in each run, WP's goals not proved were the
  checks counted). Since VERIFY-251 a run checks a rule alone, a check
  that names none of its rule's names and that WP did not prove is
  counted as its rule's, and a goal WP did not prove that no check
  counted accounts for is reported. VERIFY-251's run counted all five
  breaks, each refused, and found no unit with a nameless check or a goal
  unaccounted for; since VERIFY-252 a break not refused, or a goal
  unaccounted for, fails `15`.
- **Proofs without hypotheses.** A check "Partially proven" is proved
  with properties of its unit that the run does not prove, its loop
  invariants and its callees' contracts, which the unit's proof job
  proves.
- **diag's stdio calls.** diag's own writes are checked; not those of its
  calls of `snprintf` and `fprintf`, which VERIFY-017's trusted axioms say
  write the buffer each is given.

### Past `memcmp`'s call

WP proves a call's precondition at the call and takes it as a hypothesis
after it. Where the precondition is false in WP's model, WP proves every
goal after the call, and proves it of nothing: hypotheses that contradict
each other prove anything. VERIFY-087 looked for such points in the 27
units with WP's smoke tests, which try to prove `\false` at each
function's entry, after each call, at each loop and in code WP does not
find reachable; where a prover proves it, WP's hypotheses there
contradict each other. It found them past a call in twelve functions.
Three called `memset`, and one `memcpy` too, on a local object whose
bytes WP's typed model does not count: it counts an object in cells of
its type (a `Diag` at x86_64: 1288 bytes, 1057 cells). They are
`array_<T>_<N>_zero`, `array_<T>_<N>_from_ptr` and `diag_init`, and
store values of their types since VERIFY-087's run 2. Nine call
`memcmp`, and still do:

| functions | header |
|-----------|--------|
| `str_equal`, `bytes_equal`, `str_starts_with`, `str_ends_with` | `core/slice.h` |
| `mem_compare`, `mem_equal`, `mem_equal_bytes` | `core/memory.h` |
| `borrowed_bytes_eq` | `semantics/borrow.h` |
| `array_<T>_<N>_equal` | `data/array.h` |

Frama-C's contract of `memcmp` requires that no byte compared holds a
dangling address, `non_escaping(s, n)`. WP does not implement
`\dangling`, and compiles the predicate as `n <= 0` (VERIFY-039 G13).
Each of the nine calls `memcmp` with a length that is not 0: each returns
before the call when its length is 0, and an array's is its size. So in
WP's model the precondition is false at the call: WP leaves it unproved,
in every unit that includes the function, where it is filed by name
(VERIFY-008 Category 3, as VERIFY-039 G13 restated it), and after the
call it contradicts the length. (VERIFY-087 did not isolate this cause
from the rest of `memcmp`'s contract, whose other preconditions WP
proves.) Each of the nine requires the same of
its caller on the path that compares, in its own `\dangling`
precondition, and that one contradicts nothing.

What WP proves of these functions, then, it proves on the paths that do
not reach `memcmp`: a null operand, operands that differ in length or a
prefix longer than its string, an operand compared with itself, a length
0. On the path through the call it proves nothing:

- **The result.** Two of the nine contracts state the result of the
  comparison: `array_<T>_<N>_equal`'s behavior `compare`
  (`\result == \true <==> memcmp{Pre,Pre}(...) == 0`), and
  `borrowed_bytes_eq`'s `content_eq_def` (the result is non-zero exactly
  when the lengths agree and every byte does). On that path WP's proof of
  each is of nothing. The other seven say nothing of the result there:
  their postconditions hold of any value or speak of other paths, and
  the behaviors of `mem_compare`, `mem_equal` and `mem_equal_bytes` for
  that path have none. That the comparison is right rests on the C
  library's `memcmp` and on the tests:
  `test/core/slice_test.c`, `test/core/memory_test.c`,
  `test/semantics/borrow_test.c`, `test/data/array_test.c`.
- **The code after the call**, in these nine functions: any run-time
  check there, and any postcondition a contract adds for that path, would
  be proved of nothing too.

The nine keep `memcmp` by the author's decision at VERIFY-087, which
offered a loop over the bytes in its place. The smoke tests fail in
other places too, branches no execution reaches: an overflow branch after
a `checked_mul` that cannot overflow, `option_<T>_expect`'s call of the
handler its precondition rules out, and others VERIFY-087's run 1 lists.
There WP proves of nothing, as it should.

### WP's smoke tests, on each push

Since VERIFY-088, `16 · Smoke tests` runs WP's smoke tests on each proof
unit a push can affect (`tools/smoke/`), with the unit's options as its
proof job runs it, and fails the push if the smoke tests that fail are
not the unit's pins, by name without the statement number and by count.
The pins are 234 failures in 19 units, of the two kinds above: the nine
functions that call `memcmp`, at the call and in the code after it, in
every unit that includes them; and branches no execution reaches. A new
point where WP's hypotheses contradict each other, past a call whose
precondition WP's model makes false or under a contract that contradicts
itself, adds a failure and fails the push; so does a pinned failure that
stops failing, until its pin goes. Qed, WP's simplifier, proves the
`\false` of each of the 234 in at most 0.02 s (VERIFY-088 run 2): none
waits on a prover's time limit.

**Not claimed.** A smoke test that passes is a test, not a proof that its
point is reachable: a contradiction no prover finds in the 2 s a smoke
test has is not seen. A failure that appears where another of the same
name disappears, in the same function's code or at a call of the same
function anywhere in the unit, leaves the count as it was. The check runs
on the pushes to master that can affect a unit, and on demand; not on
pull requests.

### CBMC and CPAchecker, side by side

`18 · CBMC` and `19 · CPAchecker` run the same harnesses of `core/`,
`tools/cbmc/`'s, one for each function of `core/`'s twelve headers that
have functions but MSVC's loop in `lifetime.h`, and the two can read as
two tools over the same ground. They are not (VERIFY-253): CPAchecker
checks less of each run than CBMC does, on the same inputs, and holds a
part of the runs. The counts below are those of the last run of each, `18` #20 and `19` #19, on
the code and the runners' tables as they stand. `18` also runs
`tools/cbmc/vec.c`, the vector's six functions whose goals `frama-c-vec`
leaves unproved, on two paths, twelve runs (VERIFY-259), and
`tools/cbmc/option.c` and `tools/cbmc/result.c`, Option's six and
Result's five combinators whose goals WP leaves unproved, on one path,
eleven runs (VERIFY-260), and `tools/cbmc/bitset.c`, the bitset's twelve
functions whose goals WP leaves unproved, on two paths, 24 runs
(VERIFY-261), and the nine of VERIFY-262's five units, twelve runs,
and `tools/cbmc/saturating.c`, `saturating.h`'s thirty functions on one
path, twenty-six runs and four undecided (VERIFY-311), and
`tools/cbmc/vec_slice.c` and `pq_typed.c`, seven typed functions that the
`-CC` families leave a goal in (VERIFY-369), and `tools/cbmc/dynvec.c`,
`smallvec.c` and `dynstring.c`, the 71 functions of the three containers that
grow in the heap, on three paths, 213 runs (VERIFY-387), which `19` does
not: they are not counted here. Nor are `util/`'s eleven units, its 98
functions, which `18` verifies on two paths, 196 runs (VERIFY-389, VERIFY-406), and `19`
holds on one, 85 for signed overflow and sixteen for their claims (VERIFY-394, VERIFY-398); nor `algo/`'s 40 functions, which both
read (`tools/cbmc/algo.c`, `algo_typed.c`): CBMC verifies each, and CPAchecker
holds each free of signed overflow and decides no claim (VERIFY-370 to
VERIFY-377); nor `tools/cbmc/hashmap_typed.c`, the sixteen functions of
`data/hashmap/` on one path (VERIFY-412), nor `tools/cbmc/pq_order.c`, nine of
the priority queue's on one (VERIFY-416), which `19` does not read.

**What each checks.**

| | CBMC 5.95.1 (`tools/cbmc/cbmc.py`) | CPAchecker 4.3 (`tools/cpachecker/cpachecker.py`) |
|-|------------------------------------|---------------------------------------------------|
| how | bounded model checking: every loop unwound, each claim decided by MiniSat, its SAT solver, or by Z3 for seven runs | the analyses its default configuration chooses, side by side, value analysis, predicate abstraction, k-induction and interpolation among them; for `slice.h` and `memory.h`, its predicate analysis; no loop unwound to a bound |
| on which inputs | each harness's: every value its nondeterministic arguments take under the `requires` it assumes, within the sizes it fixes (below) | the same harnesses, through `tools/cpachecker/shim.h`, under the same assumptions: the same inputs |
| loops | unwound 65 times, and checked to need no more (`--unwinding-assertions`): a loop that could run longer on an input the harness gives fails the run, so that "verified" covers every input the harness gives, not a sample of them | taken for any number of iterations; but no loop of these harnesses runs past CBMC's 65 unwindings, as CBMC's checks show: its verdict covers no input CBMC's does not |
| what | the harness's claims; and on every run, CBMC's checks of out-of-bounds accesses, invalid pointers, signed overflow, undefined shifts and division by zero, for `ptr.h` of pointer arithmetic too | the harness's claims, against its specification "Assertion", in one run; signed overflow, under its own analysis for it, in another; not out-of-bounds accesses, invalid pointers, undefined shifts or division by zero |
| `lifetime.h`'s counter | any value (`--nondet-static`) | its initializer, 1 |
| a run's time | 600 s | 900 s of CPU, SV-COMP's; `harness_bits_popcount`, `harness_pool_reset_secure`, `harness_region_attach_arena` on `ndebug` and `no_parent` and `harness_region_register` on `strict` 1800 s; `harness_pool_reset_secure` on `release` 3000 s |
| what holds | each run verified, and each control refuted, on each path, but as (g) says | each run TRUE, and each control FALSE at its claim, but as the table below says |

**The inputs**, the same for both tools; each harness file says how:

| header | the harnesses' inputs |
|--------|-----------------------|
| `bits.h`, `checked.h` | every value of the arguments, a bit or byte position any |
| `compare.h` | every pair of values, NaNs and -0.0 among them |
| `ptr.h` | every integer; an alignment 2^s for any s below 64; a pointer `NULL`, or into one object of any size below 2^56 bytes, at any offset its `requires` allow |
| `contract.h` | every handler and every argument |
| `lifetime.h` | two calls in a row; the counter as above |
| `memory.h` | ranges in objects of 16 bytes, at any offsets and of any lengths that fit, in one object or two, `mem_swap_buf`'s in objects of 8; `mem_swap`'s buffer 8 bytes, so that it swaps in both its ways; an allocation's size any |
| `arena.h` | any arena its invariant allows, a capacity from 1 to `CANON_ARENA_MAX_SIZE`, its buffer at any address modulo 16; `arena_reset_secure`'s in an object of 32 bytes |
| `pool.h` | `pool_init`'s: sizes up to 512 bytes and counts up to 32, and either above `CANON_ARENA_MAX_SIZE`; the others': any pool of up to 32 slots of up to 512 bytes, `pool_reset_secure`'s arena in an object of 80 bytes |
| `region.h` | any Region its invariant allows, with up to `REGION_MAX_CLEANUP` hooks, 8, each slot empty or one of two hooks, and for `region_end` one of them a hook that registers another |
| `slice.h` | views into objects of 16 bytes or 8 elements, at any offset, of any length that fits; a view a function only computes with, any length its contract allows |
| `ownership.h` | `NULL`, or a pointer into an object of 8 elements, one past its end included |

Where a harness fixes a size, neither tool says anything of a larger one:
a copy of 17 bytes, a pool of 33 slots, a Region with more than 8 hooks,
which a build may allow. There the proofs, for every size but their
unproved goals, and the tests hold.

**Unit by unit, path by path.** A run is a harness on a path. "Verified"
is CBMC's verdict; TRUE is CPAchecker's, held: a run held TRUE that is not
fails `19`. "Not run" is a run the runner skips, as a record measured;
"set aside", one held FALSE at its claim, CPAchecker's false report;
"measured", runs reported that hold nothing. The letters give the reasons,
below.

| header | path | runs | CBMC | CPAchecker: claims | CPAchecker: signed overflow |
|--------|------|-----:|------|--------------------|-----------------------------|
| `bits.h` | `fallback` | 18 | 18 verified | 18 TRUE | 18 TRUE |
|  | `builtins` | 18 | 18 verified | 11 TRUE; 7 set aside (c) | 18 TRUE |
| `checked.h` | `fallback` | 35 | 31 verified, 1 with Z3; 4 not run (g) | 31 TRUE; 4 not run (b) | 31 TRUE; 4 not run (b) |
|  | `builtins` | 35 | 33 verified, 3 with Z3; 2 not run (g) | 30 TRUE; 5 not run (b) | 30 TRUE; 5 not run (b) |
| `compare.h` | `portable` | 24 | 24 verified | 24 TRUE | 24 TRUE |
| `ptr.h` | `portable` | 21 | 21 verified, 2 with Z3; 1 property set aside (g) | 21 TRUE | 21 TRUE |
| `contract.h` | `hosted` | 3 | 3 verified | 3 TRUE | 1 TRUE; 2 not run (b) |
|  | `freestanding` | 2 | 2 verified | 2 TRUE | 1 TRUE; 1 not run (b) |
| `lifetime.h` | `c11` | 1 | 1 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `gnu` | 1 | 1 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `plain` | 1 | 1 verified | 1 TRUE, the counter at 1 (f) | 1 TRUE |
| `memory.h` | `hosted` | 27 | 27 verified, 1 with Z3 | predicate analysis (e): 6 TRUE; 13 not run (b); 5 set aside (c); 3 not run (d) | 24 TRUE; 3 not run (d) |
| `arena.h` | `release` | 22 | 22 verified | 16 TRUE; 6 not run (b) | 20 TRUE; 2 not run (b) |
|  | `debug` | 23 | 23 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 23 | not a path of CBMC's (a) | 17 TRUE; 6 not run (b) | 21 TRUE; 2 not run (b) |
| `pool.h` | `release` | 21 | 21 verified | 17 TRUE; 4 not run (b) | 20 TRUE; 1 not run (b) |
|  | `debug` | 21 | 21 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 21 | not a path of CBMC's (a) | 17 TRUE; 4 not run (b) | 20 TRUE; 1 not run (b) |
| `region.h` | `default` | 12 | 12 verified | 1 TRUE; 11 not run (b) | 12 TRUE |
|  | `ndebug` | 12 | 12 verified | 4 TRUE; 8 not run (b) | 12 TRUE |
|  | `strict` | 12 | 12 verified | 2 TRUE; 10 not run (b) | 12 TRUE |
|  | `no_parent` | 11 | 11 verified | 3 TRUE; 8 not run (b) | 11 TRUE |
|  | `debug` | 12 | 12 verified | measured, no verdict (a) | measured, no verdict (a) |
|  | `debug_plain` | 12 | not a path of CBMC's (a) | 1 TRUE; 11 not run (b) | 12 TRUE |
| `slice.h` | `default` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 5 not run (b); 2 set aside (c) | 41 TRUE |
|  | `ndebug` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 5 not run (b); 2 set aside (c) | 41 TRUE |
|  | `odd` | 41 | 41 verified | predicate analysis (e): 34 TRUE; 7 not run (b) | 41 TRUE |
| `ownership.h` | `default` | 8 | 8 verified | 8 TRUE | 8 TRUE |
|  | `no_require` | 8 | 8 verified | 8 TRUE | 8 TRUE |
| **CBMC's 26 paths of `core/`** | | **471** | **465 verified; 6 not run** | **308 TRUE** | **395 TRUE** |
| **CPAchecker's 3 more** | | **56** | | **35 TRUE** | **53 TRUE** |

Each unit's control, a false claim, CBMC refutes on each path; CPAchecker
holds it FALSE at its claim on each path it holds, `lifetime.h`'s on
`plain` since VERIFY-384 (f). Where it only measures, it gives none, or,
under its default configuration, TRUE for `slice.h`'s and UNKNOWN for
`memory.h`'s (e).

So of the 465 runs CBMC verifies on `core/`, CPAchecker holds 308 TRUE
as well, by its own methods, `lifetime.h`'s on `plain` for the counter at
1 alone (f): there two tools built apart vouch for the claim. The other
157 rest on CBMC alone: 58 on the paths where CPAchecker stops at GCC's
atomics (a), 80 it does not decide within its limits (b), 16 it reports
FALSE where CBMC verifies them (c), and 3 whose claims are written in
CBMC's own primitives (d). Its signed-overflow analysis holds 395 of the
465 free of signed overflow, a second check of CBMC's.

**Why, by letter.**

- **(a) GCC's atomics.** On `lifetime.h`'s `c11` and `gnu` paths, and on
  the `debug` paths of `arena.h`, `pool.h` and `region.h`, `lifetime.h`'s
  counter is GCC's `__atomic_fetch_add`, to which C11's atomics expand
  under GCC too, and CPAchecker 4.3 stops there with an exception, without
  a verdict (VERIFY-240 to VERIFY-242): those paths stay measured.
  `debug_plain` is `debug` with the counter's plain level,
  `-DCANON_LIFETIME_NO_ATOMICS`, so that CPAchecker reaches the debug
  code: a path CBMC does not take, which differs from `debug` in that
  counter alone, whose plain level CBMC checks on `lifetime.h`'s `plain`
  (VERIFY-243).
- **(b) Not decided.** A run CPAchecker left UNKNOWN at 900 s of CPU (three
  of `region.h`'s at 1800 s, VERIFY-386), or
  without a verdict, or ended sooner as an incomplete analysis, is not
  run; nor is one of `region.h`'s that two runs on the same input left
  UNKNOWN, or found TRUE past 600 s in one. In the claims check:
  `checked.h`'s 64-bit multiplications, checked against a 128-bit
  product, four on the fallback, which CBMC leaves undecided too, and
  five through `__builtin_mul_overflow`, three of which CBMC decides with
  Z3 (VERIFY-231, VERIFY-235, VERIFY-399); all six of `arena.h`'s allocation
  functions, and `pool.h`'s `pool_init`, its two zeroing allocations and
  `pool_get_const` (VERIFY-242, VERIFY-243); all but one to four of
  `region.h`'s on each path, `region_begin` and `region_end` on every one
  (VERIFY-245 to VERIFY-247); and under the predicate analysis, `slice.h`'s
  `bytes_equal`, `str_equal`, `str_starts_with`, `str_ends_with` and
  `str_from_cstr`, on `odd` its two element accesses too, and thirteen of
  `memory.h`'s (VERIFY-247). In the signed-overflow check: of those,
  `checked.h`'s, `arena.h`'s two zeroing allocations and
  `pool_get_const`; and `contract.h`'s runs that end in the handler or in
  `abort()`, incomplete analyses within about 2 s (VERIFY-240,
  VERIFY-241). `cpachecker.py`'s `UNDECIDED`, `CLAIMS_UNDECIDED`,
  `UNDECIDED_UNDER` and `OVERFLOW_UNDECIDED` name each run, with its
  record.
- **(c) False reports, set aside.** CPAchecker reports FALSE where CBMC
  verifies the claim: `bits.h`'s seven through `__builtin_clzll`,
  `__builtin_ctzll` and `__builtin_bswap16` to `64` (VERIFY-235,
  VERIFY-236); under the predicate analysis, `slice.h`'s
  `slice_elem_get` and `slice_elem_get_unchecked` on `default` and
  `ndebug`, which compare a copied element's bytes with its source's, and
  `memory.h`'s `mem_copy`, `mem_move`, `mem_swap`, `mem_swap_buf` and
  `mem_move_bytes`, which compare bytes `memcpy` or `memmove` wrote
  (VERIFY-244 to VERIFY-247). Each is run and held FALSE at its claim: one
  CPAchecker stops reporting fails its run until its entry, in
  `SET_ASIDE` or `SET_ASIDE_UNDER`, goes.
- **(d) CBMC's own primitives.** `memory.h`'s `mem_alloc`, `mem_free` and
  `mem_alloc_array_checked` state their claims with CBMC's primitives, an
  object's size, an offset in it, the same object, a leak, which SV-COMP
  has no counterpart for: CPAchecker does not run them (VERIFY-242).
  `memory.h`'s allocations, its freeing and `malloc` failing as it may are
  CBMC's alone.
- **(e) Another configuration.** For `slice.h` and `memory.h`,
  CPAchecker's default configuration selects a value analysis that takes
  the object `malloc` gives for an unknown value: there `slice.h`'s
  control is TRUE, a counterexample CBMC finds missed, and `memory.h`'s
  UNKNOWN (VERIFY-243). Under the default their runs stay measured; their
  claims are held under the predicate analysis, told to handle `memcpy`,
  `memmove` and `memset` (VERIFY-244 to VERIFY-247).
- **(f) The counter's start.** On `plain`, CPAchecker's TRUE is for the
  counter at its initializer, 1, and CBMC's for any value. `lifetime.h`'s
  control was left out there until VERIFY-384: its claim was false for a
  counter CBMC's start allows and held from 1 (VERIFY-241). The one it makes
  since, that two calls give one id, is false from 1 too.
- **(g) What CBMC leaves.** Six runs no solver tried decides within
  minutes, `checked_mul` and `checked_mul_u64` on the fallback and
  `checked_mul_isize` and `checked_mul_i64` on both paths, are not run
  (VERIFY-215, VERIFY-399). One
  property is set aside strictly, `ptr_diff.overflow.1`: CBMC 5.95.1
  reports every negative pointer difference as a signed overflow
  (VERIFY-217). CPAchecker's signed-overflow check holds
  `harness_ptr_diff` TRUE; what it checks of a pointer difference is not
  measured here. A function a path leaves out, as its header's `#if`
  does, has no run there in either tool (`ABSENT`).

**What neither covers.**

- **Larger sizes** than a harness fixes (above).
- **More than one thread.** Both tools run one;
  `lifetime-token-concurrency` tests `lifetime.h`'s atomics across threads.
- **MSVC's loop**, `canon_lifetime_inc64_cas_`, which no GCC build
  reaches; the Win32 job's `lifetime_test` runs it (VERIFY-218).
- **Six multiplications**, `checked_mul`, `checked_mul_u64`,
  `checked_mul_isize` and `checked_mul_i64` on the fallback and the last two
  on the builtins: neither tool decides them; WP and the tests hold them.
- **A second check of memory safety, shifts and division by zero**: of
  the two, CBMC alone checks them. WP's run-time-error goals check them in
  the proof configuration ("What "no run-time error" covers", above).
- **Most of the layers above `core/`**. CBMC checks there the functions of
  `semantics/` and `data/` whose goals WP leaves unproved, and all of
  `data/hashmap/`'s, `algo/`'s and `util/`'s; CPAchecker, for signed overflow, `algo/`'s and,
  but for `log.h`'s and eight more, `util/`'s, and the claims of `parse.h`'s.

### Tools that are themselves verified

A few tools come with a machine-checked proof of their own soundness, or
with a proved checker that validates each of their results. The project
uses one, and would move to more if they became usable on its code:
maintained, under a licence that allows the library's uses, and covering
the C it is written in.

- **CompCert**, a compiler proved in Coq to preserve the meaning of the C it
  accepts. The `compcert` job builds and runs the tests with it, as
  information: its result blocks nothing, and the configurations it builds
  are not the proved one (issue #12 lists the differences).
- **Eva**, Frama-C's analyzer by abstract interpretation, is designed to be
  sound but is not itself proved, as WP is not. It needs a whole program,
  starting from a `main()`, so the proof jobs, whose units are headers, do
  not run it (`proofs-core.yml` says why). VERIFY-039's G13 and G17 probes
  ran it on small programs that call the library's functions, and it found
  real gaps there: memcmp's precondition on dangling bytes (G13) and a
  `strlen` on any pointer (G17). A program that uses the library has a
  `main()`, so Eva can analyse it through the library's own code, at a
  machine model of the user's choosing. Since VERIFY-066, `14 · Eva` runs
  it on a program for each unit (`tools/eva/programs/`), at the ten
  machine models of the proofs: every program reaches its end, none with
  an invalid call, and each program's result is pinned, every property
  Eva leaves open argued (`tools/eva/README.md`, "Pins"). To run it on
  your own program: `docs/using-eva.md`.
- **Verasco**, **SparrowBerry** and **foundational verification** (issue
  #12) are not usable on this code today, and Verasco has no port to a
  recent CompCert and no successor: `docs/for-future.md` says what each
  is, and why it waits.

**Reading a status.** In the roadmap:
- "✅ Verified" and "✅ Fully verified" (compare.h, no residual) mean that in
  this configuration WP proves every goal of the unit but the residuals
  named in `docs/deviations.md`, each with its argument;
- "✅ Verified at level 4 only" (lifetime.h) claims that for level 4 alone;
- "✅ Annotated" (contract.h), "N/A" and "Reviewed (light)" mark headers
  with no unit of their own.

Issue #12, foundational verification, records what it would take to check
the trusted base above against a formal semantics of C.

## core/primitives/checked.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified                                        |
| **Baseline commit**    | c3df659 (Canon-C CI #804)                       |
| **Functions**          | 35 of 35 annotated and proved                  |
| **Proof obligations**  | 768 / 768 discharged automatically since VERIFY-399, 1753 / 1755 before |
| **Manually discharged**| none since VERIFY-399, 2 before (see below)     |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120`         |
| **CI enforcement**     | Yes — every goal proved, none left (VERIFY-399) |
| **MC/DC coverage**     | 100% (92/92 condition outcomes; 96/96 before VERIFY-399) |
| **Line coverage**      | 100% (131/131)                                  |
| **Function coverage**  | 100% (30/30)                                    |
| **CI artifact**        | `wp-proof-checked` (full per-goal breakdown)    |

### Function inventory

The 35 functions split into two groups by verification approach:

**Overflow-detecting arithmetic (21 functions):** `checked_add`,
`checked_add_u8/u16/u32/u64`, `checked_sub`, `checked_sub_u8/u16/u32/u64`,
`checked_mul`, `checked_mul_u8/u16/u32/u64`, `checked_add_isize`,
`checked_sub_isize`, `checked_mul_isize`, and since VERIFY-399
`checked_add_i64`, `checked_sub_i64`, `checked_mul_i64`. These functions use compiler
builtins (`__builtin_*_overflow`) on GCC/Clang with portable fallback
paths for verification under `__FRAMAC__` (see VERIFY-001).
`checked_mul` takes the fallback also wherever `size_t` has neither 16,
32 nor 64 bits, and `checked_mul_isize` wherever `ptrdiff_t` has not, as
at MSP430X's large model, where GCC's builtin reports no overflow
(VERIFY-141); and `checked_mul_i64` under Clang where pointers have 32 bits,
since Clang before 14 calls a function there that GCC's library does not have.

**UB-detecting division and modulo (14 functions):** `checked_div`,
`checked_div_u8/u16/u32/u64`, `checked_div_isize`, `checked_div_i64`,
`checked_mod`, `checked_mod_u8/u16/u32/u64`, `checked_mod_isize`,
`checked_mod_i64`. These functions
have no compiler builtin equivalent — `__builtin_div_overflow` does
not exist. They are implemented directly in C under all build
configurations and verified directly without the `__FRAMAC__`
workaround. The verified code is the executed code, but on MicroBlaze,
where `checked_mod_i64` divides without the signs: GCC's own remainder of
two `long long` is wrong there (VERIFY-404).

### What is proved

- **Functional correctness**: Every function's ACSL contract (requires,
  ensures, assigns, behaviors) is verified for all possible inputs
  consistent with the preconditions. Behaviors are marked `complete`
  and `disjoint`, ensuring the specification is exhaustive and
  non-overlapping.

  For overflow-detecting functions, behaviors are
  `no_overflow` / `overflow` (with an additional `zero` behavior on
  multiplication for `a == 0 || b == 0`).

  For division and modulo, behaviors are `ok` / `div_by_zero` for
  unsigned variants, and `ok` / `div_by_zero` / `overflow` for the
  signed isize variants (where `overflow` captures the
  `ISIZE_MIN / -1` and `ISIZE_MIN % -1` UB cases).

- **Checked by CBMC too** (VERIFY-215, `18 · CBMC`): each function for
  every input, on GCC's builtins and on the fallback WP proves. Addition,
  subtraction and multiplication against the exact result, computed in a
  type twice as wide; division and modulo against where C leaves them
  undefined, with CBMC's checks of division by zero and overflow. Four
  runs are not decided by any solver tried and are left to WP and the
  tests: the 64-bit fallback's overflow check by division
  (`checked_mul`, `checked_mul_u64`) and `checked_mul_isize` on both
  paths (`tools/cbmc/`).

- **Absence of runtime errors** (`-wp-rte`): WP proves that no
  execution of any function can trigger:
  - Signed integer overflow
  - Division by zero
  - Invalid shift operations
  - Null pointer dereference
  - Out-of-bounds memory access

- **Side-effect bounding**: Every function specifies `assigns *result;`,
  proving that no memory other than `*result` is modified.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 30               | (structural)      |
| Unreachable    | 30               | (structural)      |
| Qed (internal) | 1587             | 1ms–10ms          |
| Alt-Ergo 2.6.3 | 92               | 14ms–47ms         |
| CVC5 1.2.1     | 3                | 79ms–268ms        |
| Z3 4.15.2      | 11               | 18ms–72ms         |
| Timeout        | 2                | >120s (see below) |
| **Total**      | **1753 / 1755**  |                    |

`Terminating` and `Unreachable` are WP's structural categories for
goals that are discharged without invoking an SMT solver — termination
proofs and unreachable-by-construction proof obligations. They count
toward the proved total alongside the prover-discharged goals.

The division and modulo functions added 214 new proof obligations
over the previous baseline (1541 → 1755). All 214 were discharged
automatically — most by Qed (`+174`) plus contributions from Alt-Ergo
and the structural categories. Z3 and CVC5 were not invoked on any
new goal, confirming that the div/mod contracts require no nonlinear
or modular reasoning. The two manually-discharged goals are unchanged
from the previous baseline (both belong to the original add-overflow
functions).

### Manually discharged goals

> **Note (2026-12-30, VERIFY-399): none is left.** `checked_add`'s and
> `checked_add_u64`'s portable code asks whether `a` is at most the greatest
> value less `b`, which is whether the sum fits, and no longer whether the sum
> came out below `a`, which is whether it wrapped. Nothing in that question
> wraps, and each prover alone proves both goals. What follows is how they were
> argued until then.

Two proof obligations are not discharged by any automated prover
(demonstrated **triple-prover-resistant** under Alt-Ergo + Z3 + CVC5):

1. **`typed_checked_add_overflow_ensures`**
2. **`typed_checked_add_u64_overflow_ensures`**

Both assert that when `a > USIZE_MAX - b` (or `a > 0xFFFFFFFFFFFFFFFF - b`),
the function returns `false`. The fallback implementation computes
`*result = a + b` (unsigned wraparound, well-defined in C) and returns
`*result >= a`, which is `false` when overflow occurred.

**Why provers fail**: WP formulates this in its integer memory model where
unsigned wraparound requires modular-arithmetic reasoning. None of
Alt-Ergo 2.6.3, Z3 4.15.2, or CVC5 1.2.1 close this goal because the
relationship between the mathematical sum and the wrapped result requires
reasoning about `(a + b) mod 2^64`, which is outside their default
integer theory.

**Manual proof**: When `a > USIZE_MAX - b`, the mathematical sum
`a + b > USIZE_MAX`. Under C's unsigned wraparound semantics,
`*result = (a + b) mod 2^N` where N is the width. Since the true sum
exceeds `2^N - 1`, the wrapped result satisfies
`*result = (a + b) - 2^N < a` (because `b >= 1` and the wrap subtracts
`2^N`). Therefore `*result >= a` is `false`, and the function correctly
returns `false`. QED.

**Verification**: The CI wrapper explicitly checks that exactly these
two goals time out and no others. Any additional timeout is a regression
and fails the build. The full WP output is uploaded as the
`wp-proof-checked` CI artifact for auditor inspection.

> **Note (2026-10-20, VERIFY-039, batch 6).** The proof holds with N the width
> of the type: 64, or 32 for `checked_add`'s `usize` in `frama-c-arena-32`.
> The two goals are filed by name in VERIFY-039's block "Fixed-width
> arithmetic stated over unbounded integers", whose argument states this
> proof, with the fifteen other units that pin them. The pin is unchanged:
> 1753 / 1755 at CI #1373.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Compiles `CHECKED_ASSERT_RESULT(result)` to
  `((void)0)`. The ACSL `requires \valid(result)` clause provides the
  corresponding static guarantee.

- **`-DNDEBUG`**: Standard release-mode flag. Combined with
  `CANON_NO_REQUIRE`, ensures the preprocessed source contains only the
  arithmetic logic, not the assertion infrastructure.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/primitives/checked.h
```

Expected output: `Proved goals: 768 / 768` (`1753 / 1755` with exactly 2 timeouts
before VERIFY-399).

---

## core/primitives/saturating.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | WP proves 963 of 963 goals, pinned in `4 · Proofs: core/`'s `frama-c-saturating` since VERIFY-316, as `9 · Probes`' `saturating-probe` measured them three times (VERIFY-311, VERIFY-312, VERIFY-314); `13 · Prover agreement` pins the goals one or two provers prove alone, sixteen, `16 · Smoke tests` its 166 smoke tests, none failing; `14 · Eva` runs `tools/eva/programs/saturating.c` at the ten models, and E-ACSL; `15 · MetAcsl` finds no call to check and no handler to keep |
| **Functions**          | 30, each with a contract of complete and disjoint behaviors, `assigns \nothing` |
| **Bounded model checking** | CBMC: 26 of the 30 verified for every input, against the exact result computed twice as wide; the four 64-bit products not run, undecided (below). At 32 and 16 bits, the pointer-width products verified in a local run (VERIFY-314) |
| **Tests**              | `saturating_test`: every pair of 8-bit operands, every pair of each type's edge values, pseudo-random pairs, against a reference in 128 bits; its fuzz twin on arbitrary 64-bit operands. It fails at RX at `-O2` and `-O3`, GCC's code of its reference, pinned (below) |
| **MC/DC coverage**     | 100% (190/190 condition outcomes), measured with GCC 14 as the coverage job measures it |
| **Line coverage**      | 100% (225/225)                                  |

### Function inventory

`saturating_add_T`, `saturating_sub_T` and `saturating_mul_T`, for each
`T` of `u8`, `u16`, `u32`, `u64`, `usize`, `i8`, `i16`, `i32`, `i64` and
`isize`. Each returns the exact result where it fits the type, and else
the type's maximum or minimum (0 for an unsigned type), whichever the
exact result passes. The header has no compiler builtin: the code WP
proves, CBMC checks and the tests run is the code every compiler
compiles. Addition and subtraction compare an operand with the distance
to the bound before computing (at 8 and 16 bits unsigned, the sum is
computed twice as wide); multiplication computes the product twice as
wide at 8 to 32 bits, and for `usize` and `isize` where the pointer
width has 32 bits or fewer (VERIFY-314); at 64 bits it compares an
operand with the bound divided by the other first, as `checked.h`'s
fallback does. The width is read from `SIZE_MAX` and `PTRDIFF_MAX` in
the preprocessor, so that each target compiles one form.

It is a header of its own, not part of `checked.h`, where the author
first placed it (2026-12-19): each proof unit proves every function with
a contract in its translation unit, and sixteen other units include
`checked.h`, so thirty functions there would be proved again in each of
them, moving their pinned counts. In a header that no unit includes, they
are proved once, in their own.

### CBMC

`tools/cbmc/saturating.c`, one harness a function, on one path,
`portable` (VERIFY-311). The 64-bit products, `saturating_mul_u64`,
`_usize`, `_i64` and `_isize`, compare an operand with a 64-bit quotient
and multiply in 64 bits, against a product in 128: neither MiniSat in 5
minutes nor Z3 in 10 decided one, as for `checked.h`'s fallback
multiplications (VERIFY-215), and `cbmc.py`'s `UNDECIDED` names them. The
tests and WP hold them. The job runs at the host's 64 bits, where
`saturating_mul_usize` and `_isize` take the quotient's form. Their
forms at 32 and 16 bits, the product computed in `u64` and `i64`, or
`u32` and `i32`, were verified for every input in a local run with CBMC
5.95.1 and Z3, `--32` and `--16` with a minimal `<stdint.h>` and
`<stddef.h>` of those widths, the job's flags otherwise (VERIFY-314).

### Where the test fails

`saturating_test` passes on each platform the tests run on but one,
RX at `-O3` and `-O2` (`tools/renesas/pins.txt`; `rx`, `rx-nofpu` and
`rx-be`, Release and RelWithDebInfo), where the checks of the 64-bit
unsigned functions disagree with the reference from the operands (0, 1)
on; `-O0` and `-Os` pass. The reference is what is wrong (VERIFY-313):
GCC 13.3 compiles its 128-bit difference to one `scne.l` of `b != 0`,
used both to branch, where it is meant, and for the difference's high
word, where `b == 0` is meant, so that a difference below 0 is not
clamped. The header's `saturating_sub_u64` is right; the test is kept,
and the pin names the bug.

Two more failed from VERIFY-311's run to VERIFY-313, both at the
product of two pointer-width values, and pass since VERIFY-314, which
computes it twice as wide where the pointer width has 32 bits or fewer
and divides nothing:

- **LEON3, under QEMU** (both toolchains, every build type): two negative
  operands of `saturating_mul_isize` were compared by their magnitudes,
  `-a` with `CANON_ISIZE_MAX / (-b)`, which GCC folds into
  `(-CANON_ISIZE_MAX) / b`, a division by a negative divisor, which C
  defines. Ubuntu's QEMU 8.2.2 divides by a negative SDIV divisor as if
  it were unsigned (QEMU's issue 2319), so that every `isize` product of
  two negative operands saturated there.
- **MSP430, large model, `-O0`**: TI's GCC 9.3.1 folds
  `saturating_mul_usize`'s `b <= CANON_USIZE_MAX / a` into a
  multiplication-overflow check whose code never sets its flag, so that
  no product saturated, on the hardware as under the simulator. At
  `-O3`, `-O2` and `-Os` the test was not built, the assembler refusing
  `saturating_mul_isize`'s comparison of a 20-bit operand with
  `PTRDIFF_MIN` as an immediate, as it refuses `checked_test`'s; it is
  built and passes there too since VERIFY-314's run.

### Reproduction

The probe's proof part, as the unit's job will run it:

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/primitives/saturating.h
```

---

## core/primitives/bits.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | debb202 (Canon-C CI #795)                       |
| **Functions**          | 18 of 18 annotated                             |
| **Proof obligations**  | 742 / 757 discharged automatically (98.02%)     |
| **Timeouts**           | 15 (all WP model limitations, see below)        |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120`         |
| **CI enforcement**     | Yes — exactly 15 named unproved goals expected  |
| **MC/DC coverage**     | 100% (52/52 condition outcomes)                 |
| **CI artifact**        | `wp-proof-bits` (full per-goal breakdown)       |

> **Correction (2026-10-20, VERIFY-039 batch 6 and G15).** The table gives the
> baseline's figures. Since 767a151 the job pins 745 / 757 with 12 unproved
> (first run CI #1368, held at CI #1373). Four of the fifteen were not WP
> model limitations but false postconditions: `bits_insert`'s `full_width` and
> `normal` ones and `bits_rotl`'s and `bits_rotr`'s `nonzero_shift` ones
> stated their results with shifts that ACSL reads over unbounded integers,
> where C's `<<` on a `u64` keeps the low 64 bits, so that
> `bits_rotl(0x8000000000000001, 1)`, the header's example, returns 3 where
> the postcondition asked for 2^64 + 3. G15 (9a6e1aa) casts each shift to
> `u64`, as C computes it. Three closed; `normal`'s holds for every admitted
> call since the cast and stays unproved. The twelve are true and filed by
> name in VERIFY-039's blocks, with manual proof arguments: fixed-width
> arithmetic stated over unbounded integers (seven: `bits_clear`'s complement,
> `bits_insert`'s `normal`, the two rotations' shift checks and the three byte
> swaps), the SWAR population count's range (one) and bit smearing to the next
> power of two (four). The job's roll-call is a sample of six names.

> **Note (2026-10-30, VERIFY-047 W2).** bits.h included `<intrin.h>`
> whenever `_MSC_VER` was defined. Frama-C defines it at an MSVC machine
> model, and its libc has no such header, so bits.h could not be analysed
> there. The include is now skipped under `__FRAMAC__`, where the fallback is
> forced anyway. At x86_64 the unit is unchanged. `frama-c-win64` proves it
> at `msvc_x86_64` and compares it with x86_64 by name.

> **Note (2026-11-07, VERIFY-061 phase C).** The job's roll-call names all
> twelve since this note, compared with the run's unproved goals by set
> equality; it was a sample of six. Coq proves the twelve, as WP states them,
> in `12 · Coq: bits.h` (`tools/coq`), report-only until VERIFY-061's phase C
> enforces it.

> **Note (2026-11-07, VERIFY-061, enforced from phase C's run 3).** bits.h's
> goals are proved 757 / 757: 745 by the automatic provers, this job's pin,
> and the twelve by Coq, as WP states them. `12 · Coq: bits.h` compiles each
> of the twelve proof scripts (`tools/coq/session`) as Why3 runs Coq. Each
> proof rests only on WP's theory as written into its script. The job then
> runs this job's command with Coq added, at x86_64 and at the nine machine
> models of VERIFY-060, and gets 100 / 100 at the nine functions that hold
> the twelve. The automatic provers' pins stay as they are. The `typed_cast_`
> copies of the twelve, which `frama-c-bitset` and `frama-c-hashmap` pin
> under WP's Typed+Cast model, stay pinned there.

> **Note (2026-12-09, VERIFY-214).** `18 · CBMC` checks each of the
> eighteen functions with CBMC 5.95.1 for every input: popcount is the
> number of 1 bits; clz, ctz, ffs and fls name the highest or lowest 1 bit;
> each other function computes, bit by bit or byte by byte, what its
> documentation says. On GCC's builtins and on the fallback WP proves
> (`CANON_BITS_FORCE_FALLBACK`), with CBMC's checks of signed overflow,
> undefined shifts, division by zero and bounds. Every harness is verified
> on both, the slowest the fallback's popcount, about two minutes. A false
> claim about `bits_clz` is refuted on each, and a fault put in the
> fallback's `bits_ctz` that keeps every result in its contract's range is
> refuted too (`tools/cbmc/`).

### What is proved

- **Functional correctness** for simple bit operations: `bits_test`,
  `bits_set`, `bits_toggle`, `bits_extract`, `bits_is_power_of_two`,
  `bits_ffs`, `bits_fls` — full behavioral specs with `complete` and
  `disjoint` behaviors.

- **Range and zero properties** for complex algorithms: `bits_clz`,
  `bits_ctz`, `bits_popcount` — range bounds proved, zero behavior
  proved exactly. Their full specifications, and every other function's,
  CBMC checks for every input since VERIFY-214 (below).

- **Absence of runtime errors** (`-wp-rte`) for most functions.

- **Side-effect bounding**: Every function specifies `assigns \nothing;`.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Prover         | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Qed (internal) | 701              | 1ms–12ms          |
| Alt-Ergo 2.6.3 | 12               | 20ms–44ms         |
| Z3 4.15.2      | 1                | 157ms             |
| Timeout/Unknown| 15               | >120s (see below) |
| **Total**      | **746 / 761**    |                    |

Note: CVC5 1.2.1 is invoked as a tertiary prover on this header but
closes none of the 15 unproved goals — they are demonstrated
triple-prover-resistant.

### Timeout goals (15)

All 15 are WP model limitations on bitwise reasoning. Grouped by root cause:

**Bitwise complement (3):** `bits_clear`, `bits_insert` — WP cannot
connect C's `~x` to XOR-based ACSL spec.

**SWAR popcount (1):** `bits_popcount` — magic constants + multiplication
beyond SMT reasoning.

**Rotation RTE + spec (4):** `bits_rotl`, `bits_rotr` — RTE shift check
on `64 - shift` and bitwise OR in spec.

**Next-power-of-two minimality (4):** `bits_next_power_of_two` — the
`result / 2 < value` property through bit-smearing.

**Byte swap (3):** `bits_bswap16` signed overflow RTE (u16→int promotion),
`bits_bswap32`/`bits_bswap64` multi-term OR spec timeout.

> **Correction (2026-10-20, VERIFY-039 batch 6 and G15).** The grouping is the
> baseline's. Of the complement group's three, `bits_clear`'s is true;
> `bits_insert`'s `full_width` postcondition has no complement in it and was
> false; and its `normal` one, whose complement is sound, was false through
> its shifts and is true since G15's cast. Of the rotation group's four, the
> two shift checks are true and the two postconditions were false.
> `full_width`'s and the two rotation postconditions closed at CI #1368. The
> four "minimality" goals are all four postconditions of
> `bits_next_power_of_two`'s `normal` behaviour on its smearing path, the
> minimality being the fourth.

Note: Some goals may appear as `[Unknown]` instead of `[Timeout]` across
runs — WP solver heuristics are nondeterministic. The CI enforcement
counts both combined.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/primitives/bits.h
```

Expected output: `Proved goals: 745 / 757` with 12 unproved goals, the pin
since VERIFY-039 G15 (`742 / 757` with 15 before it). Coq proves the twelve:
`tools/coq/replay.sh` (VERIFY-061).

---

## core/primitives/compare.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Fully verified — 100% automatic                |
| **Baseline commit**    | debb202 (Canon-C CI #795)                       |
| **Functions**          | 24 of 24 annotated and proved                  |
| **Proof obligations**  | 268 / 268 discharged automatically (100%)       |
| **Timeouts**           | 0                                               |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 268/268 required, 0 timeouts allowed      |
| **MC/DC coverage**     | 100% (8/8 condition outcomes)                   |
| **CI artifact**        | `wp-proof-compare` (full per-goal breakdown)    |

### What is proved

- **The result's range**: Every comparator's result is bounded to
  {-1, 0, +1}. The `(x > y) - (x < y)` branchless pattern is proved
  to always produce exactly these three values for all possible inputs.

- **The result itself** (VERIFY-362): below 0 exactly where the first value
  comes before the second, above 0 exactly where the second comes before the
  first, so 0 where they are equal; reversed in the descending ones.
  At `f32` and `f64` (VERIFY-365) a NaN comes after every number and equals a
  NaN: the predicates `cmp_before_f32` and `cmp_before_f64` say it, with
  `\is_NaN` and `\lt_float` or `\lt_double`. In a predicate, because E-ACSL
  25 stops at a clause that says it itself.

- **Total order**: that each comparator is reflexive, antisymmetric and
  transitive is proved of its code by `frama-c-compare-order`
  (VERIFY-084; "compare.h's comparators as total orders", below).

- **Which order, by CBMC** (VERIFY-216, `18 · CBMC`): for every pair of
  values, which of -1, 0 and 1 each comparator returns: the integers'
  order, ascending or descending; for `f32` and `f64` a NaN after every
  number and equal to a NaN, found by CBMC's own test of NaN, and -0.0
  equal to 0.0, as IEEE 754 compares them; descending, the reverse
  (`tools/cbmc/compare.c`). It checks the contracts' order by another tool.

- **Absence of runtime errors** (`-wp-rte`): WP proves no execution
  can trigger invalid memory access, signed overflow, division by zero,
  or null dereference — including through the void* → typed pointer
  casts in the function bodies.

- **Side-effect bounding**: Every function specifies `assigns \nothing;`,
  proving all comparators are pure functions.

- **Memory safety through void* casts**: The `-wp-model Typed+Cast`
  memory model allows WP to reason about the void* → typed pointer
  casts that every comparator performs. With the default `Typed` model,
  WP treats void* as char* and cannot connect char-level validity to
  typed pointer dereferences. `Typed+Cast` resolves this cleanly.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Prover         | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Qed (internal) | 148              | 1ms–4ms           |
| Alt-Ergo 2.6.3 | 36               | 16ms–56ms         |
| Timeout        | 0                |                    |
| **Total**      | **208 / 208**    |                    |

Note: Z3 4.15.2 and CVC5 1.2.1 are invoked as secondary and tertiary
provers. Of the 60 goals Qed does not close, 36 go to a prover, Alt-Ergo
first in this snapshot; the other 24 are Terminating (12) and Unreachable
(12), which WP closes itself (`13 · Prover agreement` #11). Each prover
alone proves the 36 but two, parts 4 of `algo_cmp_f32`'s and
`algo_cmp_f64`'s postconditions, which Z3 alone fails
(`tools/agreement/pins/frama-c-compare.txt`).

### WP memory model note

compare.h uses `-wp-model Typed+Cast` instead of the default `Typed`
model. This is necessary because every comparator takes `const void*`
parameters and casts them to typed pointers inside the function body
(e.g. `*(const u32*)a`). Frama-C's WP treats `void*` as `char*`
(sint8*) internally. With the default `Typed` model, the cast from
sint8* to uint32* is flagged as incompatible and all RTE mem_access
goals become unprovable (`Stronger` status). `Typed+Cast` relaxes
the memory model to allow these casts, which is sound because the
callers always pass correctly-typed pointers — the void* is a C
generics mechanism, not a type-punning operation.

This flag is applied to compare.h, ptr.h, slice.h, memory.h, and
arena.h (all use void* → typed pointer casts). checked.h and bits.h
do not use void* parameters and work correctly with the default
`Typed` model.

### ACSL contract conventions

- All contracts use byte-level validity: `\valid_read((char *)a + (0 .. sizeof(T) - 1))`
  instead of typed-pointer validity. This avoids the incompatible-cast
  warnings in the ACSL preconditions (the `Typed+Cast` model handles
  the cast inside the function body, not in the contract).

- All functions specify `assigns \nothing;` (24 of 24).

- Range ensures: `ensures -1 <= \result <= 1` on all 24 functions.

- Exact ensures (VERIFY-362): `\result < 0 <==>` the first value before the
  second, `\result > 0 <==>` the second before the first, on the 20 at
  integer types, the values read through a cast in the clause, and, by the
  predicates `cmp_before_f32` and `cmp_before_f64`, on the floating-point 4
  (VERIFY-365). The contracts had stated each result exactly until 71d3a43
  (2026-04-18), by behaviors, and from then to these their range alone.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/primitives/compare.h
```

Expected output: `Proved goals: 268 / 268` with 0 timeouts, the pin since
VERIFY-365 (`248 / 248` before it, `208 / 208` before VERIFY-362).

---

## compare.h's comparators as total orders

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Fully verified — 100% automatic (VERIFY-084)   |
| **Driver**             | `vmacros/vdrivers/compare_order_verify.h`, written by `tools/probes/verify-084/gen_order.py` |
| **Functions**          | 72: for each of compare.h's 24 comparators, three that call it |
| **Assertions**         | 96: `reflexive`, `antisymmetric`, `transitive_lt` and `transitive_eq` for each comparator |
| **Proof obligations**  | 3156 / 3156 discharged automatically (100%)    |
| **Timeouts**           | 0                                               |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120`, and `-inline-calls` and `-remove-inlined`, each given the 24 comparators |
| **CI enforcement**     | `frama-c-compare-order` (`4 · Proofs: core/`): 3156/3156 required; at the nine other models in `11 · Proofs: machine models`; each prover alone in `13 · Prover agreement` |

### What is proved

`algo_cmp_fn`'s documentation asks a comparator to be a total order. A
contract speaks of one call, and these properties relate two or three, so
the comparators' contracts, which state each result's range, cannot give
them. For each comparator `cmp`, the driver's three functions call it and
assert, for any `a`, `b` and `c` that meet its precondition and any `ctx`:

| function | assertion | states |
|----------|-----------|--------|
| `order_T_reflexive` | `reflexive` | `cmp(a, a) == 0` |
| `order_T_antisymmetric` | `antisymmetric` | `cmp(b, a) == -cmp(a, b)` |
| `order_T_transitive` | `transitive_lt` | `cmp(a, b) < 0 && cmp(b, c) < 0 ==> cmp(a, c) < 0` |
| | `transitive_eq` | `cmp(a, b) == 0 && cmp(b, c) == 0 ==> cmp(a, c) == 0` |

With antisymmetry, the two transitive assertions give the rest of what a
sort needs: `cmp(a, b) > 0 && cmp(b, c) > 0` implies `cmp(a, c) > 0`, and
when `cmp(a, b) == 0`, `cmp(a, c)` and `cmp(b, c)` have the same sign.
That step is argued, not proved.

### How

`-inline-calls` replaces each call by the comparator's body, a `_desc`
comparator's call to its ascending one too, so WP proves the assertions of
the comparators' code, not of their contracts; `-remove-inlined` takes the
comparators out of the unit, which `frama-c-compare` proves. The kernel
keeps each inlined body's contract as a statement contract, which WP has
not supported since Frama-C 23; the inlined bodies' reads are checked by
`-wp-rte`'s run-time checks. RPP, Frama-C's plug-in for relational
properties, proves them by self-composition too, but needs Frama-C 33.

WP splits each floating-point comparator's assertion on every combination
of the four paths of each inlined body (both NaN, one NaN either way,
neither): 4, 16 and 64 parts for one, two and three calls, of which Qed
closes those whose paths contradict. The 3156 goals: 672 the assertions'
(80 for the 20 integer comparators, one each; 592 for the 4 floating-point
ones), 744 run-time checks, 1596 parts of the 72 functions' `assigns
\nothing`, and Terminating 72 and Unreachable 72; 2780 by Qed.

### What shows it is the code's

VERIFY-084's probe ran two controls (`9 · Probes` #29). Without the
inlining, WP proves none of the 96 assertions: each times out, the
comparators' contracts relating no two calls. With it, WP proves none of
26 false ones (`tools/probes/verify-084/compare_order_false.h`): for each
comparator, `cmp(b, a) == cmp(a, b)`, false wherever two values compare
unequal; and for `f32` and `f64`, that C's `x == x` holds, false for a NaN.
Every part of the false assertions on which the values can compare unequal
stays unproved, so WP's model has unequal values and NaNs, and the proofs
of the 96 cover them.

### Prover breakdown

Each prover alone, as `13 · Prover agreement` runs it: Alt-Ergo and CVC5
each prove the 3156; Z3 fails ("Failed") 16, each floating-point
comparator's assertions' last part, the path on which every value compared
is a number, as it fails parts 4 of `algo_cmp_f32`'s and `algo_cmp_f64`'s
postconditions in `frama-c-compare`. The 16 are the unit's pins
(`tools/agreement/pins/frama-c-compare-order.txt`). No proof takes a
prover over half a second.

### Machine models, Eva and E-ACSL

The same 3156 goals, all proved, at `cortex_m4`, `rv64_lp64` and
`msvc_x86_64` (the probe); since VERIFY-084's run 2, at the nine models of
`11 · Proofs: machine models`, pinned by class. `tools/eva/programs/compare_order.c`
calls each of the 72 functions on every value, pair and triple of a few
values of its type (an integer type's bounds, 0, 1 and -1; for `f32` and
`f64` a NaN, the infinities, -1, -0, +0 and 1), the comparators called, not
inlined: Eva checks the 96 assertions at those values at the ten models,
and E-ACSL as the program runs.

### Reproduction

```bash
C=algo_cmp_u8,algo_cmp_u8_desc,algo_cmp_u16,algo_cmp_u16_desc,algo_cmp_u32,algo_cmp_u32_desc,algo_cmp_u64,algo_cmp_u64_desc,algo_cmp_i8,algo_cmp_i8_desc,algo_cmp_i16,algo_cmp_i16_desc,algo_cmp_i32,algo_cmp_i32_desc,algo_cmp_i64,algo_cmp_i64_desc,algo_cmp_usize,algo_cmp_usize_desc,algo_cmp_isize,algo_cmp_isize_desc,algo_cmp_f32,algo_cmp_f32_desc,algo_cmp_f64,algo_cmp_f64_desc
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -inline-calls "$C" -remove-inlined "$C" \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  vmacros/vdrivers/compare_order_verify.h
```

Expected output: `Proved goals: 3156 / 3156` with 0 timeouts.

---

## core/primitives/ptr.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | debb202 (Canon-C CI #795)                       |
| **Functions**          | 21 of 21 annotated                             |
| **Proof obligations**  | 1729 / 1739 discharged automatically (99.43%)   |
| **Timeouts**           | 10 (all documented under VERIFY-006)            |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 1729/1739 ptr.h-own goals with 10 named residuals; full WP run reports 1949/1959 (incl. checked.h substrate; 1943/1953 before VERIFY-023's four `ensures`) |
| **MC/DC coverage**     | 100% (42/42 condition outcomes)                 |
| **CI artifact**        | `wp-proof-ptr` (full per-goal breakdown)        |

> **Correction (2026-10-20, VERIFY-039 batch 6, G14 and G16).** The table and
> the sections below give the baseline's figures and readings. Since 767a151
> the job pins 1952 / 1958 with 6 unproved, all true (first run CI #1368, held
> at CI #1373). Before G14 to G17 it pinned 1959 / 1975 with 16: the ten
> below, and six pointer postconditions given to `ptr_align_up`'s and
> `ptr_align_down`'s `nonnull` behaviours at VERIFY-026. Ten of the sixteen
> did not hold for every admitted call, and all ten are gone: the handler's
> two (G14), category 3's two calls and the six pointer postconditions (G16),
> as the notes below say. The six left are checked.h's two and `align_up`'s
> and `align_down`'s formulas, filed by name in VERIFY-039's block on
> fixed-width arithmetic, and `align_padding`'s formula and
> `ptr_align_padding`'s `\result < align`, filed by name under VERIFY-008's
> Category 2. The Baseline note's "ptr.h's source has not materially changed"
> no longer holds: VERIFY-023 and VERIFY-026 gave five `nonnull` behaviours
> their results, and G16 restated `align_padding` and the two rounding
> functions. The ptr.h-own figure of 1729 / 1739 was not re-measured after
> VERIFY-023.

### Baseline note

ptr.h's own verification baseline is **1729 / 1739** — the proof
obligations belonging to ptr.h's own functions, with 10 documented
residuals (VERIFY-006). This number has not changed since the
original v1.3.0 verification at commit `debb202` (Canon-C CI #795,
Apr 22 2026); ptr.h's source has not materially changed since.

The CI step, however, runs Frama-C on ptr.h *with all `#include`s
expanded into the translation unit*, so its output reports the
combined obligation count for ptr.h plus everything ptr.h pulls in.
On master, ptr.h `#include`s checked.h, so the CI step today reports
**1949 / 1959** (1943 / 1953 before VERIFY-023) instead of 1729 / 1739. The +214 difference is the
12 division and modulo functions added to checked.h at commit
`c3df659` (CI #804, Apr 27 2026) — see VERIFY-002 and the checked.h
section. Those 214 obligations belong to checked.h, not to ptr.h;
they are counted separately in checked.h's own row of the per-header
table. The CI wrapper uses the 1949/1959 figure for enforcement (1943/1953 before VERIFY-023)
because that's what WP reports, but the substantive ptr.h baseline
is 1729/1739.

The 10 named residuals (VERIFY-006) are the same goals before and
after c3df659 — none of the 214 inherited obligations entered the
unproved list.

### What is proved

- **Functional correctness**: Every function's ACSL contract is
  verified — alignment predicates (`is_power_of_two`, `is_aligned`),
  alignment arithmetic (`align_up`, `align_down`, `align_padding`),
  pointer arithmetic (`ptr_offset`, `ptr_retreat`, `ptr_diff`,
  `ptr_span`), bounds checking (`ptr_in_range`, `ptr_range_in_range`,
  `ptr_is_valid`, `ptr_is_aligned`), and element indexing
  (`ptr_elem`, `ptr_elem_const`, `ptr_or`, `ptr_or_const`). Behaviors
  are marked `complete` and `disjoint` where applicable.

  > **Note (2026-11-05, VERIFY-059).** Until VERIFY-059 the contracts of
  > `ptr_in_range` and `ptr_range_in_range` stated their result only for a
  > null argument, so "functional correctness" held of them only there;
  > `ptr_range_in_range` returned true for a range starting past the
  > region's end, and no goal could see it. Both now compare addresses as
  > `uintptr_t` values, and each contract states its result; the twelve
  > goals of the two results are proved in every unit that includes ptr.h.

- **Checked by CBMC too** (VERIFY-217, `18 · CBMC`): each function for
  every input its `requires` allow, at 64 bits, its pointers into an
  object of any size below 2^56 bytes, the offsets CBMC models. An
  alignment by shifts, not by the masks of the code or the contracts: the
  least multiple at least a size or an address, the greatest at most, the
  least padding to one; an offset, a difference and a range by offsets in
  the object; `NULL` where the function takes it; and no contract of ptr.h
  failing, its handler failing the harness. Two results the contracts do
  not state are checked there, `ptr_diff`'s, the offsets' difference, and
  `ptr_is_aligned`'s for a pointer; and, in that other form, what four of
  the six goals WP leaves unproved state, the four of ptr.h's own:
  `align_up`'s, `align_down`'s and `align_padding`'s results and
  `ptr_align_padding`'s bound. One property CBMC 5.95.1 reports false,
  every negative pointer difference a signed overflow, is set aside
  strictly; `ptr_diff`'s value is checked for every pair
  (`tools/cbmc/`).

- **Absence of runtime errors** (`-wp-rte`): WP proves no execution
  can trigger signed overflow, division by zero, invalid shifts, null
  dereference, or out-of-bounds access — including through the
  pointer-to-integer casts used in alignment computations.

- **Side-effect bounding**: Every function specifies `assigns \nothing;`.
  All functions are pure with respect to memory.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Prover         | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Qed (internal) | 1563             | 1ms–10ms          |
| Alt-Ergo 2.6.3 | 83               | 16ms–45ms         |
| CVC5 1.2.1     | 3                | 81ms–255ms        |
| Z3 4.15.2      | 11               | 20ms–69ms         |
| Timeout        | 10               | >120s (see below) |
| **Total**      | **1729 / 1739**  |                    |

The CI WP step reports 1949/1959 (1943/1953 before VERIFY-023) because its run includes checked.h
(via `#include`). The breakdown above is for ptr.h's own goals; the
inherited substrate goals are counted under checked.h in the per-
header table.

### Timeout goals (10)

All 10 are documented as **triple-prover-resistant** under Alt-Ergo
2.6.3 + Z3 4.15.2 + CVC5 1.2.1. They fall into four categories:

**Transitive checked.h overflow (2):**
`typed_cast_checked_add_overflow_ensures`,
`typed_cast_checked_add_u64_overflow_ensures` — the same two goals
documented in VERIFY-002 (checked.h), re-emitted when checked.h is
included in the ptr.h proof run.

**Align formula ensures (3):** `typed_cast_align_up_ensures`,
`typed_cast_align_down_ensures`, `typed_cast_align_padding_ensures` —
WP integer theory cannot bridge bitwise AND with complement
(`~(a - 1)`) and arithmetic multiples-of-a equality.

**Ptr_align call-chain preconditions (3):**
`typed_cast_ptr_align_up_call_align_up_requires_3`,
`typed_cast_ptr_align_padding_call_align_padding_requires_3`,
`typed_cast_ptr_align_padding_nonnull_ensures_part2` — arise when
ptr.h call sites reconstruct align_up / align_padding preconditions
through pointer-to-integer (`uintptr_t`) casts. The Typed+Cast model
allows the casts but cannot carry the numeric bounds across the
round-trip.

**Contract handler non-termination (2):**
`typed_cast_contract_default_handler_loop_invariant_established`,
`typed_cast_contract_default_handler_terminates` — under `__FRAMAC__`,
contract.h replaces `contract_default_handler`'s body with `while(1) {}`,
the standard ACSL idiom for a non-returning function. WP correctly
identifies the function as non-terminating; the `terminates` goal and
the loop-invariant establishment goal are unprovable by construction,
which is the intended semantics of a panic handler.

> **Correction (2026-10-20, VERIFY-039 batch 6, G14 and G16).** Only the first
> two categories stand, and both are true. Category 2's obstacle is not a
> bridge to multiples of `align`, which the three formulas do not state:
> `align_up`'s and `align_down`'s is C's complement and wrap in the width, and
> `align_padding`'s the bound that rounding by a mask keeps, an identity
> VERIFY-008's Category 2 names, under which it is filed. Category 3's two
> calls were false for an address within `align - 1` bytes of the top of the
> address space, which nothing in the contracts excluded: on a 32-bit build
> `ptr_align_up` returned NULL for a non-null pointer. No bound was lost in
> the round trip; nothing bounded the address. Since f83ad1c `align_padding`
> computes `(0 - n) & (align - 1)` and requires no bound on `n`, and
> `ptr_align_up` requires that `p`'s address fit; both calls' goals are gone
> or proved, and the category's third goal, `ptr_align_padding`'s bound, is
> true and filed with `align_padding`'s. Category 4's two were false for every
> call, not unprovable by construction: the invariant was `\false`, which
> holds in no state, and the handler's contract stated no `terminates` clause,
> so WP 29 checked the default, that it terminates, for a loop that never
> ends. Since c9ac146 the handler states `terminates \false;` and its loop
> carries no invariant: the invariant's goals are gone and the termination is
> proved, in every unit that includes contract.h.

Full goal list and manual proof arguments: see VERIFY-006 in
docs/deviations.md.

### WP memory model note

ptr.h uses `-wp-model Typed+Cast` for the same reason as compare.h:
byte-level pointer arithmetic in `ptr_offset`, `ptr_retreat`,
`ptr_elem` and related functions performs `void*` → `u8*` casts to
compute byte offsets. The soundness argument (ISO C99 §6.3.2.3¶7) is
identical: callers supply correctly-aligned pointers, and the casts
preserve the referenced byte range.

### ACSL contract conventions

- Pointer validity uses byte-level ranges: `\valid((char *)p + (0 .. size - 1))`
  to allow Typed+Cast to bridge the void* → u8* conversion.

- All functions specify `assigns \nothing;` (21 of 21). The
  `wp:pedantic-assigns` warnings observed in the CI output are
  advisory — they note that pointer-returning functions would benefit
  from `assigns \result \from ...` clauses for tighter caller
  assumptions. This is a precision-refinement opportunity for future
  work, not a soundness concern.

- The `nonnull` behaviors on `ptr_align_up`, `ptr_align_down`,
  `ptr_offset`, `ptr_offset_const`, and `ptr_retreat` carry no
  `ensures` clause. The empty body is deliberate (see VERIFY-006
  forward-implication note); strengthening it would require WP to
  discharge the uintptr_t round-trip on ptr.h's own bodies, which is
  the VERIFY-006 cat 3 limitation. Downstream headers inherit
  call-chain residuals as a consequence — see VERIFY-009 cats 2a
  and 2d for arena.h's instances.

- Contract handler (`core/primitives/contract.h`) under `__FRAMAC__`
  uses `ensures \false` + `exits \false` + `terminates \false` +
  `loop invariant \false` to specify non-returning semantics. The two
  resulting unproved goals (see Category 4 above) are the ACSL
  manifestation of the non-termination contract and are correct by
  construction.

> **Correction (2026-10-20, VERIFY-039).** Two bullets above no longer hold.
> The `nonnull` behaviours they call empty state their results: VERIFY-023
> gave `ptr_offset`'s and `ptr_offset_const`'s, VERIFY-026 `ptr_align_up`'s,
> `ptr_align_down`'s and `ptr_retreat`'s, and G16 restated the two rounding
> functions' as the result's address, which need not lie in `p`'s object.
> `ptr_is_aligned`'s states none, the clause `mem_is_aligned`'s two goals
> want. And the handler's contract did not state `terminates \false` until G14
> (c9ac146), which also removed its `loop invariant \false`: the two goals
> were false, not correct by construction, and are gone.

> **Note (2026-11-04, VERIFY-058).** `ptr_offset`, `ptr_offset_const` and
> `ptr_retreat` admitted any `n`, so for an admitted call their result could
> leave its object, which C leaves undefined (6.5.6p8). `-wp-rte` does not
> check a computed pointer; VERIFY-057's probe, run with
> `-warn-invalid-pointer`, found the three goals on these results false.
> Each now requires `in_object`: its result null, in `p`'s object or one past
> its end. `ptr_elem` and `ptr_elem_const`, which call them, require the same
> of `base + index * elem_size`. The code is unchanged; every caller in a
> verified unit proves the clause (104 goals), and the probe's three goals
> are proved in each unit that includes ptr.h.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Same as checked.h — compiles runtime NULL
  checks away; ACSL `requires` clauses provide static guarantees.

- **`-DNDEBUG`**: Standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/primitives/ptr.h
```

Expected output: `Proved goals: 981 / 985` with 4 unproved goals, the pin
since VERIFY-399 (`1966 / 1972` since VERIFY-059; `1954 / 1960` since VERIFY-058;
`1952 / 1958` since VERIFY-039 G14 and G16, `1959 / 1975`
with 16 before them;
`1949 / 1959` with 10 at VERIFY-023, `1943 / 1953` before it). (Each total
reflects the full WP run on ptr.h's translation unit, including
checked.h. ptr.h's own contribution is 1729 / 1739; the +214 are
checked.h's div/mod goals — see Baseline note above.)

---

## core/slice.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | 1e0d0fe (Canon-C CI #821)                       |
| **Functions**          | 27 of 27 non-macro functions annotated (22 until VERIFY-400) |
| **Proof obligations**  | 379 / 394 discharged automatically (96.19%)     |
| **Timeouts**           | 15 (all documented under VERIFY-007)            |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 379/394 with 15 named goals expected      |
| **MC/DC coverage**     | 100% (72/72 condition outcomes since VERIFY-400; 93.1%, 54/58, before — see MCDC-002) |
| **CI artifact**        | `wp-proof-slice` (full per-goal breakdown)      |

> **Correction (2026-10-20, VERIFY-039 batch 6, G13, G14 and G17).** The
> table's proof figures are the baseline's. Since 767a151 the job pins
> 390 / 398 with 8 unproved (first run CI #1368, held at CI #1373). Seven of
> the fifteen below were false for calls the contracts admitted, and closed at
> CI #1368: the handler's two (G14, as in ptr.h's section); memcmp's validity
> of each pointer at `bytes_equal` and `str_equal`, which their contracts did
> not establish at a zero length; and strlen's string requirement, which
> `str_from_cstr` did not state (G17). Since 64f4bd1 the two equality
> functions return true at a zero length before memcmp, and `str_from_cstr`
> and `borrowed_str_from_cstr` require
> `cstr == \null || valid_read_string(cstr)`. The eight left are memcmp's
> danglingness preconditions at the four functions that call it. They were
> false for admitted calls too, the bytes of a pointer to a freed block
> compared, until G13's repair (7624d8c): each function now requires that no
> byte it compares hold a dangling address. They hold for every admitted call,
> wait on WP's `\dangling`, and are filed by name under VERIFY-008's
> Category 3. The zero-length returns add four MC/DC outcomes, all covered.

### Function inventory

slice.h provides four type families with different verification scope:

**bytes_t (mutable byte view) — 9 functions, all annotated and proved:**
`bytes_from`, `bytes_empty`, `bytes_as_const`, `bytes_is_empty`,
`bytes_at`, `bytes_equal`, `bytes_slice`, `bytes_take`, `bytes_skip`.

**cbytes_t (read-only byte view) — 7 functions, annotated and proved:**
`cbytes_from`, `cbytes_empty`, and since VERIFY-400 `cbytes_is_empty`,
`cbytes_at`, `cbytes_slice`, `cbytes_take`, `cbytes_skip`.

**str_t (read-only character view) — 11 functions, annotated and proved:**
`str_from`, `str_from_cstr`, `str_empty`, `str_is_empty`, `str_equal`,
`str_starts_with`, `str_ends_with`, `str_slice`, `str_take`, `str_skip`,
`str_as_bytes`.

**DEFINE_SLICE(T) macro — 14 generated functions per instantiation,
documentation only:** The C preprocessor strips ACSL annotations inside
`#define` bodies before macro expansion, so the macro-generated
functions (`slice_T_from`, `slice_T_at`, `slice_T_first`, etc.) are not
WP-verified in this baseline. Contract specifications were retained in
the macro body as human-readable comments — superseded by VERIFY-025,
which turns them into live ACSL contracts under `-CC` (115/115 proved,
zero residuals, and one latent defect found: F1). These functions are
validated by unit testing (90 tests in `test/core/slice_test.c`),
fuzzing, and full MC/DC coverage on the i32 instantiation (VERIFY-400). Full
WP verification of the macro family will require a separate
`slice_verify.h` driver instantiating `DEFINE_SLICE(i32)` outside
the macro context — planned for a future commit if the certification
target requires it. (This is the same driver pattern option now uses —
see the semantics/option section below and VERIFY-014.)

### What is proved

- **Type invariants**: slice.h defines three named ACSL predicates
  (`bytes_invariant`, `cbytes_invariant`, `str_invariant`) and four
  validity predicates with `{L}` memory-state labels (`bytes_valid_read`,
  `bytes_valid_write`, `cbytes_valid`, `str_valid`). Every function
  carries the appropriate predicate as a precondition. They admit a view
  of nothing, `{NULL, 0}`, and WP proves what each function gives of one:
  that is where the `!ptr` checks of the functions that cut a view lead
  (MCDC-002, retired at VERIFY-400).

- **Functional correctness for non-libc functions** (22 of 27): Full
  behavioral specs with `complete` and `disjoint` behaviors on
  multi-case functions (`bytes_at`, `bytes_slice`, `bytes_skip`,
  `str_slice`, `str_skip`, `str_from_cstr`).

- **Functional correctness of the comparisons** (4 of 27), since VERIFY-396:
  `bytes_equal`, `str_equal`, `str_starts_with` and `str_ends_with` are true
  exactly where the bytes they compare are the same, by the predicates
  `bytes_same` and `str_same`. WP proves it from what Frama-C's contract of
  `memcmp` says of a result of 0. VERIFY-007 had left it to testing.

- **Functional correctness of `str_from_cstr`**, since VERIFY-400: the view
  has the string's pointer and its length, `strlen`'s, and NULL gives the
  empty view. And `bytes_take` and `str_take` say how much they take, where
  they said only what it is at most.

- **Absence of runtime errors** (`-wp-rte`): WP proves no execution
  of any annotated function can trigger signed overflow, invalid
  memory access, null dereference, or out-of-bounds access through
  the void* → u8* casts in the byte-construction functions.

- **Side-effect bounding**: Every function specifies `assigns \nothing;`.
  All slice operations are pure with respect to memory. The
  `wp:pedantic-assigns` warnings observed in the CI output are
  advisory — they note that pointer-returning functions
  (`bytes_at` specifically) would benefit from `assigns \result \from ...`
  clauses for tighter caller assumptions. This is a
  precision-refinement opportunity for future work, not a soundness
  concern.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 12               | (structural)      |
| Unreachable    | 15               | (structural)      |
| Qed (internal) | 292              | 0.6ms–11ms        |
| Alt-Ergo 2.6.3 | 54               | 16ms–73ms         |
| Z3 4.15.2      | 2                | 65ms              |
| Timeout        | 15               | >120s (see below) |
| **Total**      | **375 / 390**    |                    |

The 15 unproved goals belong to three documented categories (see
VERIFY-007); that WP proves the four functions of MCDC-002 whole is
verified separately by the wrapper's
`MCDC-002 functions with WP residuals: 0/4` diagnostic, which
confirms none of `bytes_slice`, `bytes_skip`, `str_slice`, or
`str_skip` appear in the unproved list.

CVC5 1.2.1 is invoked as a tertiary prover but closes none of the 15
unproved goals — they are demonstrated triple-prover-resistant.

### Timeout goals (15)

All 15 are documented as triple-prover-resistant. They fall into three
categories:

**memcmp call-site preconditions (12):** Four per `bytes_equal` and
`str_equal` (two `valid_*` on the bytes_t variant, two `danglingness_*`
on each), two per `str_starts_with` and `str_ends_with`.
Goal-name pattern:
`typed_cast_<func>_call_memcmp_requires_<aspect>` where `<aspect>`
ranges over `valid_s1`, `valid_s2`, `danglingness_s1`,
`danglingness_s2`. The `valid_*` obligations appear only on the
bytes_t variants because the str_t variants close them through
`str_valid` predicate reasoning; the `danglingness_*` obligations
appear on all four equality functions. The eight `initialization_*`
obligations formerly in this category were closed in VERIFY-012 by
stating `\initialized` as an explicit precondition on each equality
function — WP discharges initialization once the contract asserts it,
even though `\dangling` remains unimplemented.

These are not solver-strength residuals. WP itself reports the
limitation during the proof run:

```
[wp] FRAMAC_SHARE/libc/string.h:38: Warning:
  Allocation, initialization and danglingness not yet implemented
  (\dangling{L}((char *)s + i))
```

ACSL's `memcmp` standard-library contract requires the caller to
establish that both buffer ranges are fully valid, fully initialized,
and non-dangling. slice.h's `bytes_valid_write` and `str_valid`
predicates establish validity, but the initialization and danglingness
obligations cannot be discharged because the underlying logic is not
yet implemented in Frama-C 29 for `\dangling`. (Initialization, by
contrast, WP *can* discharge once stated — see VERIFY-012; that is how
the eight `initialization_*` goals were closed.)

**strlen valid_string precondition (1):**
`typed_cast_str_from_cstr_call_strlen_requires_valid_string_s` —
ACSL's `strlen` logic function requires the caller to establish
`valid_string(s)` (a null-terminated string with valid memory through
the terminator). slice.h's `str_from_cstr` deliberately omits this
precondition because adding `requires valid_read_string(cstr)` would
introduce a soundness dependency on Frama-C's `-frama-c-stdlib`
configuration that no other Canon-C header requires. The cost (one
documented residual) is much smaller than the cost (project-wide
stdlib dependency for one function).

**Transitive contract.h handler non-termination (2):**
`typed_cast_contract_default_handler_terminates`,
`typed_cast_contract_default_handler_loop_invariant_established`
— same two goals as VERIFY-006 category 4. slice.h includes
contract.h transitively through the `require_msg` calls in its
constructor functions, so the unprovable-by-construction goals are
re-emitted in the slice.h proof run. These are not new slice.h
residuals; they are the same goals counted in VERIFY-006 reappearing.

> **Correction (2026-10-20, VERIFY-039 batch 6, G13, G14 and G17).** The three
> categories' readings above do not hold as written. The `valid_*` goals were
> pinned at `str_equal` as at `bytes_equal`, and at both they were false at a
> zero length, where libc's `valid_read_or_empty` asks each pointer for a
> block and the contracts asked nothing (G17). The danglingness goals were not
> the verifier's alone: `\dangling` is a property of the bytes compared, which
> no contract required free of dangling addresses (G13). The strlen trade
> weighed a dependency every unit that verifies slice.h already takes, libc's
> contracts being checked at each call, and kept a call that the contract
> admitted and C does not (G17). The handler's pair was false, not unprovable
> by construction (G14). See the note under the summary for the repairs.

Full goal list and per-goal Qed-and-prover timing: see VERIFY-007 in
`docs/deviations.md`. The CI artifact `wp-proof-slice` contains the
verbatim WP output for auditor inspection.

### MCDC-002 closure

> **Correction (2026-12-31, VERIFY-400).** The four checks are reached, by a view
> of nothing, `{NULL, 0}`, which the invariants admit. No test had cut one; the
> tests do now, and `slice.h` is at 72 of 72. WP proves what the functions give
> there, not that nothing gets there. MCDC-002 is retired. What follows is how it
> read until then.

The MCDC-002 deviation documents four `!ptr` defensive branches in
`bytes_slice`, `bytes_skip`, `str_slice`, and `str_skip` that are
unreachable in MC/DC isolation through the public API. WP discharges
these branches statically under the type invariant predicates — none
of the four functions appears in the unproved goal list. The slice.h
CI wrapper explicitly verifies this with the diagnostic line `MCDC-002
functions with WP residuals: 0/4`. See the MCDC-002 status update in
`docs/deviations.md` for the formal closure record. gcov measurement
reads 54/58 (93.1%) since VERIFY-039 G17, whose zero-length returns in
`bytes_equal` and `str_equal` add four outcomes, all covered (50/54,
92.6%, on the post-Commit-9 surface before it; see the 2026-07-24
MCDC-002 note in docs/deviations.md), because gcov instruments the source
rather than the proof; the two evidence streams complement rather than
converge.

### WP memory model note

slice.h uses `-wp-model Typed+Cast` for the same reason as compare.h
and ptr.h: the constructors `bytes_from`, `cbytes_from`, and the
macro-generated `slice_T_as_bytes`/`slice_T_as_cbytes` perform
`void*` → `u8*` casts. The default `Typed` model rejects these casts
and every RTE mem_access goal becomes unprovable. Soundness argument
identical to VERIFY-005 / VERIFY-006: callers supply correctly-typed
pointers, and the casts preserve the referenced byte range.

### ACSL contract conventions

- Type invariants are encoded as named predicates rather than inline
  conditions, so the same predicate text is reused across function
  contracts. This makes the predicates available as lemmas for WP
  and keeps the contracts readable.

- Validity predicates carry `{L}` memory-state labels because they
  reference memory; bare invariant predicates do not because they
  test only the {ptr, len} structural relationship.

- Contracts use byte-level validity for memory ranges:
  `\valid((u8 *)ptr + (0 .. len - 1))` to allow Typed+Cast to bridge
  the void* → u8* conversion at the contract level.

- Equality functions (`bytes_equal`, `str_equal`, `str_starts_with`,
  `str_ends_with`) say when they are true, in one clause, `content`, since
  VERIFY-396, beside the structural ones they had (length mismatch
  returns false, same pointer returns true, a prefix or suffix of no
  length returns true), which follow from it and stay for the provers.

- `str_from_cstr` states that its result's length is `strlen(cstr)`, in
  Frama-C's own `strlen`, which the proofs of `util/` use since VERIFY-390.
  VERIFY-007 had left it to testing (VERIFY-400).

- All functions specify `assigns \nothing;` (27 of 27). The single
  `wp:pedantic-assigns` warning on `bytes_at` is precision-refinement
  opportunity, not a soundness concern.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Same as the other verified headers —
  compiles `require_msg` runtime NULL checks away; ACSL `requires`
  clauses provide static guarantees.

- **`-DNDEBUG`**: Standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/slice.h
```

Expected output: `Proved goals: 531 / 539` with 8 unproved goals, the pin
since VERIFY-400 (`410 / 418` since VERIFY-396; `390 / 398` since VERIFY-039 G14 and G17;
`379 / 394` with 15 before them).

---

## core/memory.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | b3e668b (Canon-C CI #841)                       |
| **Functions**          | 27 of 27 non-macro functions annotated          |
| **Proof obligations**  | 2829 / 2872 discharged automatically (98.50%) — 2823 / 2866 before VERIFY-023 |
| **Timeouts**           | 43 (all documented under VERIFY-008)            |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 2829/2872 with 43 named goals expected (2823/2866 before VERIFY-023; set unchanged) |
| **MC/DC coverage**     | 100% (130/130 condition outcomes since VERIFY-428; 126/126 since VERIFY-402; 88.1%, 111/126, before) |
| **CI artifact**        | `wp-proof-memory` (full per-goal breakdown)     |

> **Note (2026-10-30, VERIFY-047 W1).** The predicate `is_aligned_addr`,
> used by `mem_is_aligned`'s behaviours, cast the pointer and the mask to
> `unsigned long`. On 64-bit Windows (LLP64) that type is 32 bits, so the
> casts truncated. For an alignment above 2^32, the predicate then held of
> pointers the code, which computes through `uintptr_t`, reports unaligned.
> It casts through `uintptr_t` now. At x86_64 the two types are the same,
> and the normalised ASTs differ only in the typedef's name. The two
> behaviours' `ensures` were already pinned residuals, so no prover had
> seen the difference. Found by reading.

> **Correction (2026-10-20, VERIFY-039).** The table and the sections below
> give the baseline's figures, brought up to date at VERIFY-023. Since a79b69d
> the job pins 2848 / 2879 with 31 unproved (first run CI #1369, held at
> CI #1373), each true for every admitted call. They are 14 inherited,
> checked.h's 2, ptr.h's 4 and slice.h's 8, and 17 own: three \fresh /
> \freeable goals, VERIFY-008's Category 1; six of integer theory,
> `mem_align`'s and `mem_align_to`'s four and `mem_get_alignment`'s two, its
> Category 2; six memcmp danglingness goals, its Category 3; and
> `mem_is_aligned`'s two, filed under VERIFY-039's block on a clause the code
> establishes and the specification omits. The inherited part moved with the
> substrate's repairs, G14's, G16's and G17's among them, and the own part as
> the notes on categories 2a, 2b and 2c below say; each step is in the job's
> pin comment.

### Function inventory

memory.h provides safe wrappers around `memcpy`, `memmove`, `memset`,
`memcmp`, `malloc`, and `free`, plus alignment helpers and
bytes_t/cbytes_t slice variants. The 27 user-facing functions split
into three groups by verification surface:

**Group 1 — alignment and allocation (9 functions):**
`mem_regions_overlap`, `mem_alloc`, `mem_free`,
`mem_alloc_array_checked`, `mem_align`, `mem_align_to`,
`mem_is_aligned`, `mem_get_alignment`, `mem_is_power_of_two`.

**Group 2 — raw memory operations (11 functions):**
`mem_copy`, `mem_move`, `mem_zero`, `mem_secure_zero`, `mem_set`,
`mem_compare`, `mem_equal`, `mem_is_all`, `mem_is_zero`, `mem_swap`,
`mem_swap_buf`.

**Group 3 — bytes_t/cbytes_t variants (7 functions):**
`mem_copy_bytes`, `mem_move_bytes`, `mem_zero_bytes`,
`mem_set_bytes`, `mem_equal_bytes`, `mem_is_zero_bytes`,
`mem_secure_zero_bytes`.

**Type-safe macros — documentation only:** `mem_alloc_type`,
`mem_alloc_array`, `mem_zero_type`, `mem_zero_array`,
`mem_secure_zero_type`, `mem_copy_type`, `mem_equal_type`. Each is an
expression, a call of one of the header's functions with a size, the two
allocators' with a cast too, and has no function of its own to carry a
contract, so it is documented but not directly WP-verified. (Until
VERIFY-258 this note gave DEFINE_SLICE's reason, that the preprocessor
strips ACSL from a macro body, which VERIFY-025 corrected: `-CC` keeps
it.)
`mem_alloc_array` is the most security-critical macro because it
performs `sizeof(Type) * count` arithmetic; its overflow safety is
provided transitively through `mem_alloc_array_checked`, which the
macro routes through. Validation is by unit testing on a representative
type (i32) plus the dedicated overflow-test cases in
`test/core/memory_test.c`.

### What is proved

- **ACSL predicates**: memory.h defines four named predicates —
  `regions_overlap` (two byte regions overlap iff each starts within
  the other's range), `is_aligned_addr` (a pointer is aligned to a
  power-of-2 boundary iff its low bits are zero), `mem_valid_read`
  (size-zero is trivially valid; otherwise every byte is readable),
  and `mem_valid_write` (size-zero is trivially valid; otherwise every
  byte is writable). Every function carries the appropriate predicate
  as a precondition.

- **Functional correctness with complete behavior splits** (16 of 27
  functions): Full behavioral specs with `complete` and `disjoint`
  behaviors covering NULL handling, zero-size handling, and the
  primary functional case. Functions in Group 1 (`mem_regions_overlap`,
  `mem_alloc`, `mem_free`, `mem_alloc_array_checked`, `mem_align`,
  `mem_align_to`, `mem_is_aligned`, `mem_get_alignment`,
  `mem_is_power_of_two`) and most of Group 2 carry these full specs.

- **Functional correctness with partial behavior splits, same-pointer
  fast paths** (3 of 27 functions): `mem_compare`, `mem_equal`, and
  `mem_equal_bytes` add a `same_pointer` behavior covering both-NULL
  and same-non-NULL cases, plus separate behaviors for length
  mismatch, NULL handling, and the primary `memcmp` case. The `memcmp`
  behavior is partial — full equality semantics are deferred to
  testing for the same reason as slice.h's `bytes_equal`/`str_equal`
  (see VERIFY-008 category 2c).

- **Non-overlap preconditions** (3 of 27 functions): `mem_copy`,
  `mem_copy_bytes`, `mem_swap`, and `mem_swap_buf` carry top-level
  `requires !regions_overlap(...)` clauses. (`mem_swap_buf` carries
  three pairwise non-overlap clauses for a/b, a/scratch, b/scratch.)
  These preconditions guarantee `memcpy` semantics; callers needing
  to copy overlapping regions must use `mem_move` instead.

- **Loop invariants on byte-scanning functions** (2 of 27 functions):
  `mem_secure_zero` and `mem_is_all` carry ACSL `loop invariant`,
  `loop assigns`, and `loop variant` annotations on their byte-by-byte
  loops. WP discharges all loop-related goals automatically.

- **Absence of runtime errors** (`-wp-rte`): WP proves that no
  execution of any function can trigger signed overflow, division by
  zero, invalid shifts, null dereference, or out-of-bounds access
  through the void* → u8*/char* casts in the byte-region functions.

- **Side-effect bounding**: Functions that modify memory specify
  `assigns ((char *)dest)[0 .. size - 1];` (or the equivalent
  `bytes_t.ptr` form). Functions that do not modify memory specify
  `assigns \nothing;` — applies to all alignment helpers, predicates,
  and read-only operations.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 60               | (structural)      |
| Unreachable    | 63               | (structural)      |
| Qed (internal) | 2427             | 0.88ms–11ms       |
| Alt-Ergo 2.6.3 | 248              | 12ms–180ms        |
| CVC5 1.2.1     | 5                | 62ms–81ms         |
| Z3 4.15.2      | 16               | 14ms–45ms         |
| Timeout        | 40               | >120s             |
| Unknown        | 3                | (solver gave up)  |
| **Total**      | **2819 / 2862**  |                    |

The 43 unproved goals (40 `[Timeout]` + 3 `[Unknown]` + 0 `[Failed]`)
belong to seven categories — three memory.h-own and four inherited
from substrate headers. CVC5 contributes 5 closures; Z3 contributes
16; Alt-Ergo carries the bulk of the SMT load (248 goals) at typical
times in the tens of milliseconds.

The CI wrapper sums Timeout + Unknown + Failed because WP may
reclassify the same goal between Timeout and Unknown across runs
depending on solver heuristics — what matters is that the goal is not
proved, not which category it lands in.

### Timeout goals (43)

All 43 are documented as triple-prover-resistant. They fall into
seven categories: 4 inherited from already-verified substrate (23
goals total) and 3 memory.h-own (20 goals total).

**Inherited from VERIFY-002 (2):**
`typed_cast_checked_add_overflow_ensures`,
`typed_cast_checked_add_u64_overflow_ensures` — re-emerge in the
memory.h proof run because memory.h includes checked.h transitively
through `mem_alloc_array_checked`'s call to `checked_mul`. Same goals
as in VERIFY-002 and VERIFY-006.

**Inherited from VERIFY-006 categories 2–4 (8):**
- 3 `align_*_ensures` (cat 2): `typed_cast_align_up_ensures`,
  `typed_cast_align_down_ensures`, `typed_cast_align_padding_ensures`.
- 3 `ptr_align_*` call-chain preconditions (cat 3):
  `typed_cast_ptr_align_up_call_align_up_requires_3`, related.
- 2 contract handler non-termination (cat 4):
  `typed_cast_contract_default_handler_terminates`, related.

**Inherited from VERIFY-007 categories 1–2 (13):**
- 12 memcmp call-site preconditions on slice.h's
  `bytes_equal`/`str_equal`/`str_starts_with`/`str_ends_with` —
  re-emerge here because memory.h includes slice.h transitively
  through bytes_t/cbytes_t. (Down from 20: the 8 `initialization_*`
  goals were closed upstream in VERIFY-012.)
- 1 strlen valid_string precondition on
  `typed_cast_str_from_cstr_call_strlen_requires_valid_string_s`.

**memory.h-own category 2a — \fresh / \freeable allocation
reasoning (5):** `mem_alloc_assigns_normal_part2`,
`mem_alloc_nonzero_size_ensures_part2`, `mem_free_assigns_normal`,
`mem_free_call_free_requires_freeable`,
`mem_alloc_array_checked_nonoverflow_ensures_part3`.

These cannot be discharged because Frama-C 29's libc spec for
`malloc` and `free` uses ACSL clauses that the verifier has not yet
implemented. WP itself reports the limitation:

```
[wp] FRAMAC_SHARE/libc/stdlib.h:427: Warning:
  Allocation, initialization and danglingness not yet implemented
  (allocation: \fresh{Old, Here}(\at(\result,wp:post),\at(size,wp:pre)))
```

This is the same root cause as VERIFY-007 category 1
(`\dangling{L}` and `\initialization`) — different ACSL primitives,
same verifier-side feature gap.

> **Correction (2026-10-20, VERIFY-039 G18).** Two of the five were not a
> feature gap. `mem_alloc_assigns_normal_part2` and `mem_free_assigns_normal`
> are `mem_alloc`'s and `mem_free`'s frames, `assigns \nothing`, and libc's
> contracts let malloc and free change the heap's state, the ghost
> `__fc_heap_status`: each frame was false for a call that allocates or frees.
> WP implements frames, and the inclusion it checked was false. Since 806bdeb
> the wrappers state `allocates \result;` or `frees ptr;` and
> `assigns __fc_heap_status;`, as libc states them, and both frames are proved
> in every unit that includes memory.h. The other three are true and wait on
> WP's `\fresh` and `\freeable`, as above; VERIFY-008's Category 1 lists them.

**memory.h-own category 2b — WP integer theory / bitwise alignment
(9):** `mem_align_normal_ensures_part3`,
`mem_align_normal_ensures_2_part3`, `mem_align_to_normal_ensures_part3`,
`mem_align_to_normal_ensures_2_part3`,
`mem_is_aligned_nonnull_aligned_ensures`,
`mem_is_aligned_nonnull_unaligned_ensures`,
`mem_get_alignment_assert_rte_signed_overflow`,
`mem_get_alignment_nonnull_ensures_part2`,
`mem_get_alignment_nonnull_ensures_2_part2`.

WP's integer theory cannot bridge bitwise alignment formulas
(`(addr & (alignment - 1)) == 0`) with the modular formulation
(`addr % alignment == 0`). Same root cause as VERIFY-006 category 2
(ptr.h's `align_up`, `align_down`, `align_padding`); memory.h
re-emits the limitation at its own call sites because it specifies
alignment ensures clauses in the modular form (the natural
mathematical formulation in an `ensures` clause).

> **Correction (2026-10-20, VERIFY-036 F1 and VERIFY-039).** Of the nine, one
> was false and closed at VERIFY-036 F1:
> `mem_get_alignment_assert_rte_signed_overflow`, an overflow of
> `-(intptr_t)addr` at an address with only its top bit set, `0x80000000` on a
> 32-bit target; the negation is unsigned since f1ba2de. `mem_is_aligned`'s
> two do not belong to integer theory: `ptr_is_aligned`'s `nonnull` behaviour
> states no result, so WP has no fact about the value `mem_is_aligned`
> returns. They are filed under VERIFY-039's block on a clause the code
> establishes and the specification omits, whose retirement is that clause.
> The six left are VERIFY-008's Category 2, whose argument states the mask
> identity and the lowest set bit's.

**memory.h-own category 2c — memcmp call-site danglingness (6):**
2 each on `mem_compare`, `mem_equal`, `mem_equal_bytes` —
`requires_danglingness_s1/s2`. (Down from 12: the
`requires_initialization_s1/s2` pair on each function was closed in
VERIFY-012 by an explicit `\initialized` precondition. WP discharges
initialization once the contract states it; `\dangling` remains
unimplemented.)

Identical root cause to VERIFY-007's danglingness residual. memory.h
directly calls `memcmp` from these three functions, so the same
residual class re-emerges at memory.h's call sites.

> **Correction (2026-10-20, VERIFY-039 G13).** These six, and slice.h's eight,
> were false for calls the contracts admitted: `\dangling` is a property of
> the bytes compared, not of the pointer passed, and comparing the bytes of a
> pointer to a freed block met every precondition of the three functions and
> made memcmp's false. Since 7624d8c each function requires, on its path to
> memcmp, that no byte it compares hold a dangling address. The goals hold for
> every admitted call and wait on WP's `\dangling`, which WP 29 does not
> implement. VERIFY-008's Category 3 lists the six and files slice.h's eight
> and borrow.h's four by name.

Full goal list and per-category manual proof arguments: see
VERIFY-008 in `docs/deviations.md`.

### Round 3 contract-shape fix

memory.h's verification took three rounds to reach the stable
2805/2862 baseline. Round 1 annotated 9 functions and produced a
larger residual count. Round 2 extended annotation to all 27
functions and reduced toward the final shape — but 10 of the
remaining residuals were contract-shape errors, where non-overlap
preconditions sat inside a behavior's `assumes` rather than as
top-level `requires`. Round 3 (commit `b3e668b`, Canon-C CI #841)
hoisted the non-overlap preconditions to top-level requires on
`mem_copy`, `mem_copy_bytes`, `mem_swap`, and `mem_swap_buf`,
removing those 10 contract-shape residuals without introducing any
new ones. Final count (at the round-3 baseline): 57 residuals,
byte-identical inherited count (31) between rounds 2 and 3. (VERIFY-012
later lowered this to 43 = 23 inherited + 20 own, by closing the
initialization sub-class; that closure is a contract addition, not a
contract-shape fix, and likewise left the substrate fingerprint intact.)

The round 3 fix is the empirical confirmation of the composable-
verification thesis: contract-level edits within memory.h removed
exactly memory.h's own contract-shape residuals and produced zero
ripple in the substrate's residual fingerprint.

### MCDC reference

memory.h's bytes_t/cbytes_t variants (`mem_copy_bytes`,
`mem_move_bytes`, `mem_zero_bytes`, `mem_set_bytes`,
`mem_equal_bytes`, `mem_is_zero_bytes`, `mem_secure_zero_bytes`)
inherit slice.h's `bytes_t` invariant rather than introducing new
public {ptr, len} types. Their checks of the pointer and the length are for
a view of nothing, `{NULL, 0}` or a pointer with no length, which the
invariant admits, and the contracts say what each function gives there: this
section had them out of reach until VERIFY-402. The tests pass such a view on
either side, and a size of 0, and memory.h is covered whole, with no
deviation of its own.

### WP memory model note

memory.h uses `-wp-model Typed+Cast` for the same reason as compare.h,
ptr.h, and slice.h: the byte-region functions perform `void*` →
`char*`/`u8*` casts (e.g. `(char *)dest + (0 .. size - 1)` in the
ACSL ranges, `(const u8 *)src` in the bodies). The default `Typed`
model rejects these casts and every RTE mem_access goal becomes
unprovable. Soundness argument identical to VERIFY-005, VERIFY-006,
VERIFY-007: callers supply correctly-typed pointers, and the casts
preserve the referenced byte range.

### ACSL contract conventions

- Predicates carry `{L}` memory-state labels when they reference
  memory (`mem_valid_read`, `mem_valid_write`, `regions_overlap`),
  and bare labels otherwise (`is_aligned_addr` operates on integer
  arithmetic only).

- Validity preconditions use the disjunctive form
  `dest == \null || src == \null || size == 0 || mem_valid_write(...)`,
  which encodes the NULL/zero-safe contract uniformly across all
  byte-region functions. The behavior split below the requires
  enumerates the four cases.

- Non-overlap preconditions on `mem_copy`, `mem_copy_bytes`,
  `mem_swap`, and `mem_swap_buf` are top-level `requires` clauses.
  An earlier round 2 attempt placed them inside a behavior's
  `assumes`, which produced contract-shape residuals because WP's
  "complete behaviors" check needed every input case covered (the
  `assumes` left the overlapping-regions case in no behavior) and
  WP's call-site discharge of `memcpy`'s separation precondition
  needed the non-overlap fact available at the call site (which is
  outside any behavior's lexical scope). Top-level `requires`
  resolves both issues simultaneously — see the round 3 fix above.

- `mem_compare`/`mem_equal`/`mem_equal_bytes` have a `same_pointer`
  behavior matching `a == b` (covers both-NULL and same-non-NULL),
  followed by NULL-handling, zero-size, and the primary `memcmp`
  behavior. This pattern matches the C source's branching and lets
  WP discharge the structural cases automatically.

- `mem_secure_zero` and `mem_is_all` carry loop annotations — `loop
  invariant 0 <= i <= size`, `loop invariant \forall integer k; ...`,
  `loop assigns i, p[0 .. size - 1]`, `loop variant size - i`. WP
  discharges all loop-related goals automatically.

- All 27 functions specify `assigns` correctly: `\nothing` for
  predicates and pure functions, the modified byte range for
  destructive operations.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Same as the other verified headers —
  compiles `require_msg` runtime NULL checks away; ACSL `requires`
  clauses provide static guarantees.

- **`-DNDEBUG`**: Standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/memory.h
```

Expected output: `Proved goals: 2105 / 2134` with 29 unproved goals, the pin
since VERIFY-428 (`2081 / 2110` since VERIFY-413; `2046 / 2075` since VERIFY-400; `1925 / 1954` since VERIFY-399; `2910 / 2941` since VERIFY-396; `2872 / 2903` since VERIFY-390; `2868 / 2899` since VERIFY-376; `2856 / 2887` since VERIFY-059; `2844 / 2875` since VERIFY-058;
`2842 / 2873` since the VERIFY-008 overlap fix, CI #1380;
`2848 / 2879` since VERIFY-039
G18, `2829 / 2872` with 43 at VERIFY-023, `2823 / 2866` before it).
(The Timeout/Unknown split varies run to run; only the union is pinned.)

---

## core/arena.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | f53bddb (Canon-C CI #962)                       |
| **Functions**          | 22 of 22 non-macro functions annotated          |
| **Proof obligations**  | 3444 / 3527 discharged automatically (97.65%) — 3430 / 3521 before VERIFY-023 |
| **Timeouts**           | 89 (all documented under VERIFY-009)            |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 3444/3527 with 83 named goals expected (3430/3521 and 91 before VERIFY-023 closed 8 misattributed residuals; see the reading note in VERIFY-009) |
| **MC/DC coverage**     | 97.0% (64/66 condition outcomes since VERIFY-402; 89.4%, 59/66, before — see MCDC-003) |
| **Line coverage**      | 100% (97/97)                                    |
| **CI artifact**        | `wp-proof-arena` (full per-goal breakdown)      |

> **Note (2026-10-20, VERIFY-039).** The table and the sections below give the
> baseline's figures and categories, brought up to date at VERIFY-023. Since
> a79b69d the job pins 3523 / 3556 with 33 unproved (first run CI #1369, held
> at CI #1373): memory.h's 31, inherited, and 2 own, `arena_alloc_zero`'s and
> `arena_alloc_aligned_zero`'s zero-content postconditions. Those two are
> true, filed by name under VERIFY-017's byte-view block: `mem_zero` states
> the bytes it zeroes through `char *`, the postconditions read them through
> `u8 *`, and WP's typed model keeps the two in separate arrays. The four own
> categories below are retired, 2d at VERIFY-023, 2a and 2b at VERIFY-036 F3
> and F4, and 2c at VERIFY-039's batch 5; VERIFY-009's notes say how each
> closed, and the job's pin comment gives each step.

### Function inventory

arena.h provides a linear bump allocator with explicit lifetime
control — 22 user-facing functions across init/reset, allocation,
zero variants, try variants, query, checkpoint/rollback, and byte
views.

**Group 1 — init / reset (3 functions):** `arena_init`, `arena_reset`,
`arena_reset_secure`. All three are 100% proved (no residuals).

**Group 2 — allocation (2 functions):** `arena_alloc`,
`arena_alloc_aligned`. These carry the bulk of arena.h's own
residuals (cats 2a and 2b in VERIFY-009).

**Group 3 — zero variants (2 functions):** `arena_alloc_zero`,
`arena_alloc_aligned_zero`. Wrapper-delegation residuals inherited
from Group 2 (cat 2c in VERIFY-009).

**Group 4 — try variants (2 functions):** `arena_try_alloc`,
`arena_try_alloc_aligned`. Wrapper-delegation residuals (cat 2c
continued).

**Group 5 — query (5 functions):** `arena_capacity`, `arena_remaining`,
`arena_used`, `arena_is_empty`, `arena_is_full`. All five are 100%
proved.

**Group 6 — checkpoint / rollback (2 functions):** `arena_mark`,
`arena_reset_to`. Both are 100% proved.

**Group 7 — byte views (3 functions):** `arena_as_bytes`,
`arena_buffer_bytes`, `arena_free_bytes`. The first two are 100%
proved; `arena_free_bytes` carries cat 2d's 2 residuals.

**Debug-only inline (1 function under `CANON_ARENA_DEBUG`):**
`arena_stats`. Conditionally compiled; verified when the flag is set,
absent otherwise.

**Type-safe allocation macros — documentation only:**
`arena_alloc_type`, `arena_alloc_array`, `arena_alloc_type_zero`,
`arena_alloc_array_zero`. Each is an expression, a call of `arena_alloc`
or `arena_alloc_zero` with a size and a cast, and in the array macros an
overflow guard, and has no function of its own to carry a contract, so it
is documented but not directly WP-verified. (Until VERIFY-258 this note
gave DEFINE_SLICE's reason, that the preprocessor strips ACSL from a
macro body, which VERIFY-025 corrected.)
Validation is by unit testing on representative types in
`test/core/arena_test.c`.

Of the 22 user-facing functions, **10 are 100% proved** with no
residuals: `arena_init`, `arena_reset`, `arena_reset_secure`,
`arena_reset_to`, `arena_mark`, `arena_capacity`, `arena_remaining`,
`arena_used`, `arena_is_empty`, `arena_is_full`. The remaining 12
functions carry the 46 own residuals across cats 2a/2b/2c/2d.

### What is proved

- **ACSL predicates**: arena.h defines three named ACSL predicates:
  `is_power_of_two_logic(n)` (mirrors ptr.h's `is_power_of_two` C
  function inside the ACSL identifier namespace),
  `arena_invariant(a)` (validity of arena struct, capacity bound by
  `CANON_ARENA_MAX_SIZE`, offset bounded by capacity, buffer fully
  valid), and `arena_can_fit{L}(a, size, alignment)` (the predicate
  that captures whether a `size`-byte allocation at `alignment`
  alignment will fit). The `mark_in_arena` predicate composes
  `arena_invariant` with the constraint `mark <= a->offset`.

- **Functional correctness with complete behavior splits** (the
  bulk of the surface): `arena_alloc` and `arena_alloc_aligned` carry
  three-way splits (`size_zero` / `fits` / `does_not_fit`) with
  `complete` and `disjoint` behaviors. The init / reset / query /
  checkpoint groups carry `null_arena` / `non_null` or analogous
  two-way splits.

- **Invariant preservation**: WP proves `arena_invariant` is preserved
  by every public function that modifies the arena. This is the
  substrate fact MCDC-003 leans on to argue that the offset and its
  padding never pass `usize` in `arena_alloc` and `arena_alloc_aligned`.

- **Pointer validity on allocation results**: When `arena_alloc`
  succeeds, the returned pointer satisfies
  `\valid((u8*)\result + (0 .. size - 1))`. This is one of the four
  `fits_ensures` parts that fully discharge for non-residual cases.

- **Absence of runtime errors** (`-wp-rte`): WP proves no execution
  of any annotated function can trigger signed overflow, division by
  zero, invalid shifts, null dereference, or out-of-bounds access
  through the void* → u8* casts in `arena_alloc`'s pointer
  arithmetic.

- **Side-effect bounding**: Mutating functions specify
  `assigns *arena;` (and `assigns *arena, *out;` for the try
  variants). Read-only functions specify `assigns \nothing;`. WP
  discharges assigns clauses fully except for the 10 cat 2c
  wrapper-delegation residuals where the parent's assigns clause is
  itself partially unproved.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 69               | (structural)      |
| Unreachable    | 72               | (structural)      |
| Qed (internal) | 2889             | 0.88ms–14ms       |
| Alt-Ergo 2.6.3 | 327              | 12ms–220ms        |
| CVC5 1.2.1     | 3                | 65ms–110ms        |
| Z3 4.15.2      | 23               | 14ms–62ms         |
| Timeout        | 83               | >120s             |
| Unknown        | 6                | (solver gave up)  |
| **Total**      | **3383 / 3472**  |                    |

The 89 unproved goals (83 `[Timeout]` + 6 `[Unknown]` + 0 `[Failed]`)
belong to eight categories — four arena.h-own (46 goals total) and
four inherited groups (43 goals total). The exact category and prover
breakdowns above reflect the typical distribution across CI runs; WP
may reclassify Timeout/Unknown goals between runs depending on solver
heuristics.

The CI wrapper sums Timeout + Unknown + Failed because what matters
is that the goal is not proved, not which category it lands in. The
named-goal enforcement (per-pattern check in the wrapper) catches
both count regressions and silent renames.

### Timeout goals (89)

All 89 are documented as triple-prover-resistant. The 43 inherited
goals are byte-identical to memory.h's full residual surface
(VERIFY-008's 23 inherited from substrate + 20 memory.h-own).
arena.h is the first downstream header to include memory.h in WP
scope, so memory.h's own residuals re-emerge here unchanged — every
inherited goal name matches an already-documented goal from VERIFY-002,
VERIFY-006, VERIFY-007, or VERIFY-008.

The 46 arena.h-own residuals split into four categories:

**Category 2a — arena_alloc / arena_alloc_aligned ptr_span call-site
preconditions (8):** Four per function, matching the goal-name
pattern `typed_cast_arena_alloc{_aligned}_call_ptr_span_requires{,_2,_3,_4}`.
arena_alloc's body computes the alignment pad through ptr_offset →
ptr_align_up → ptr_span; WP cannot reconstruct ptr_span's
preconditions through ptr_align_up's empty `nonnull` behavior. Same
structural pattern as VERIFY-006 cat 3 (ptr.h ptr_align_up
call-chain). See VERIFY-006's forward-implication note for the
substrate-side root cause.

**Category 2b — arena_alloc / arena_alloc_aligned fits / does_not_fit
ensures (26):** The deepest residual class. The behavioral contracts
on arena_alloc and arena_alloc_aligned relate the C bump-pointer
update to `arena_can_fit`'s let-bindings (`\let pad = (alignment -
(cur % alignment)) % alignment`); WP cannot prove the C pad
(computed through ptr_align_up's uintptr_t round-trip) equals the
ACSL pad (modular arithmetic). 13 residuals per function: 4 ×
`fits_ensures_part{2,3,4,5}` + 4 × `fits_ensures_2_part{2,3,4,5}` +
3 × `fits_ensures_3_part{2,3,4}` + 1 × `does_not_fit_ensures_part5` +
1 × `does_not_fit_ensures_2_part5`. The category exists because
arena.h made a deliberate spec choice: keep `arena_can_fit` in
readable mathematical form rather than rewriting it as bitwise-
axiomatic form matching ptr_align_up's body. The readable form
preserves auditability; the proof cost is the 26 residuals.

**Category 2c — zero / try wrappers (10):** Wrapper-delegation
residuals inherited from cat 2b through the four wrappers
`arena_alloc_zero`, `arena_alloc_aligned_zero`, `arena_try_alloc`,
`arena_try_alloc_aligned`. Each wrapper's 2–3-line body delegates to
arena_alloc / arena_alloc_aligned, picking up the parent's
fits-ensures and assigns residuals at the wrapper's own ensures
clauses. If cat 2b closes (via spec restructuring), cat 2c closes
with it.

**Category 2d — arena_free_bytes helper calls (2):**
`arena_free_bytes` returns either `bytes_empty()` or
`bytes_from(ptr_offset(buffer, offset), capacity - offset)`. WP
cannot reconstruct bytes_from's two `requires` clauses through
ptr_offset's empty `nonnull` behavior. Same root cause as cat 2a.

Full goal list, per-category manual proof arguments, and the
forward-implication trace from VERIFY-006's empty `nonnull` behaviors
to arena.h cats 2a/2c/2d: see VERIFY-009 in `docs/deviations.md`.

### MCDC-003 cross-reference (no closure check in this wrapper)

> **Correction (2026-12-31, VERIFY-402).** Two of the six are out of reach, not
> six. The second question of the guard is taken by a request for nearly all of
> `usize`, and the two "macro artifacts" were the debug counter's own question,
> which an allocation after a rollback answers with no. `arena.h` is at 64 of 66.

MCDC-003 documents 6 of arena.h's 64 condition outcomes as
unreachable: 4 overflow-guard subconditions in arena_alloc /
arena_alloc_aligned at lines 346 and 401 (structurally unreachable
under `arena_invariant` + `CANON_ARENA_MAX_SIZE = CANON_GB = 2^30`),
plus 2 release-build macro no-op artifacts on `arena_debug_update_`
calls at lines 356 and 411 (gcov-14 instrumentation artifact, not
real conditions).

Unlike slice.h's MCDC-002 closure block (which the CI wrapper verifies
with a `MCDC-002 functions with WP residuals: 0/4` diagnostic),
arena.h's WP step does *not* include an analogous MCDC-003 closure
check. The reason: slice.h's MCDC-002 functions (`bytes_slice`,
`bytes_skip`, `str_slice`, `str_skip`) are 100% proved — verifying
they don't appear in residuals is meaningful. For arena.h, MCDC-003's
affected functions (arena_alloc, arena_alloc_aligned) DO appear in
the residual list under cats 2a and 2b — they carry 13 WP-resistant
goals each. A "function not in residuals" check would always fail
and is not the right shape for arena.h's situation.

Cross-stream MCDC-003 evidence is provided differently: the WP
verification of `arena_invariant`-preservation across all alloc paths
establishes the substrate fact that combined with
`CANON_ARENA_MAX_SIZE`'s value yields the line 346/401 cond 0
unreachability. The line 346/401 cond 1 unreachability is purely
mathematical (independent of any constant). gcov's per-line debug
step surfaces the specific unreachable subconditions for human review
against `docs/deviations.md` MCDC-003.

### WP memory model note

arena.h uses `-wp-model Typed+Cast` for the same reason as compare.h,
ptr.h, slice.h, and memory.h: arena.h performs void* → u8* casts in
`arena_init` (the user-supplied buffer is `void*`, stored as `u8*`),
in the byte views (`arena_as_bytes`, `arena_buffer_bytes`,
`arena_free_bytes`), and indirectly through `ptr_offset` /
`ptr_align_up` in the allocators. The default `Typed` model rejects
these casts and every RTE mem_access goal becomes unprovable.
Soundness argument identical to VERIFY-005 through VERIFY-008:
callers supply correctly-typed pointers, and the casts preserve the
referenced byte range.

### ACSL contract conventions

- `arena_invariant` is the central named predicate. Every public
  function that takes a non-NULL Arena pointer carries
  `requires arena == \null || arena_invariant(arena);` (or just
  `requires arena_invariant(arena);` for functions that don't
  tolerate NULL, like arena_alloc). The predicate is preserved by
  every mutating function — WP discharges this fully.

- `arena_can_fit{L}(a, size, alignment)` used ACSL let-bindings for
  readability. The trade-off is that WP must compose the let-bound
  expressions with the C body's bitwise alignment formula, producing
  cat 2b's 26 residuals. An alternative formulation using a function
  call (e.g. `pad_for(cur, alignment)`) instead of let-bindings was
  considered and rejected — see VERIFY-009 for the rationale. Since
  VERIFY-067 its terms are written out, with no `\let`: Frama-C 29's
  Eva stops with an internal error on a `\let` bound to an address
  converted to an integer, which the predicate has bound since
  VERIFY-036 F4 (VERIFY-066's probe). The predicate means the same; the
  comment above it reads it with the names the let-bindings gave.

- `arena_alloc` and `arena_alloc_aligned` carry three-way behavior
  splits: `size_zero` (assumes `size == 0`, ensures `\result ==
  \null`), `fits` (assumes `size > 0 && arena_can_fit(...)`, ensures
  valid pointer and bumped offset), `does_not_fit` (assumes
  `size > 0 && !arena_can_fit(...)`, ensures `\result == \null` and
  unchanged offset). All three are `complete` and `disjoint`.

- The try variants (`arena_try_alloc`, `arena_try_alloc_aligned`)
  carry a `null_out` / `non_null_out` split based on the `out`
  parameter's nullness. The contract pins the alignment between the
  bool result and the dereferenced out pointer:
  `\result <==> (*out != \null)`. This is what made closing line 510
  (the compound-return `out != NULL && p != NULL` aligned-variant
  test gap) the actionable improvement at CI #962 — see MCDC-003's
  history section.

- The `assigns` clauses are tight: mutating functions specify
  `assigns *arena;` (and `assigns *arena, *out;` for the try
  variants under `non_null_out`). Read-only functions specify
  `assigns \nothing;`. WP discharges all assigns clauses fully
  except for the 10 cat 2c wrapper-delegation residuals.

- All 22 functions are annotated; macro-generated typed allocators
  (`arena_alloc_type`, etc.) are documented but not directly
  verified, being expressions over these functions ("Type-safe
  allocation macros", above; VERIFY-258).

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Same as the other verified headers —
  compiles `require_msg` runtime NULL checks away; ACSL `requires`
  clauses provide static guarantees.

- **`-DNDEBUG`**: Standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/arena.h
```

Expected output: `Proved goals: 2862 / 2893` with 31 unproved goals, the pin
since VERIFY-428 (`2838 / 2869` since VERIFY-413; `2727 / 2758` since VERIFY-400; `2606 / 2637` since VERIFY-399; `3591 / 3624` since VERIFY-396; `3553 / 3586` since VERIFY-390; `3549 / 3582` since VERIFY-376; `3537 / 3570` since VERIFY-059; `3525 / 3558` since VERIFY-058;
`3517 / 3550` since the VERIFY-008 overlap fix, CI #1380;
`3523 / 3556` since VERIFY-039
G18, `3444 / 3527` with 83 at VERIFY-023, `3430 / 3521` and 91 before it).
(The Timeout/Unknown split varies run to run; only the union is pinned.)
The 43 inherited goals are byte-identical
to memory.h's full residual surface (see VERIFY-009 inherited
residuals table); the 48 own goals split across cats 2a (8) / 2b (26)
/ 2c (10) / 2d (2).

---

## core/pool.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | b2644ba (Canon-C CI #972)                       |
| **Functions**          | 19 of 19 non-macro functions annotated; 21 of 21 since API-001 |
| **Proof obligations**  | 3914 / 4009 discharged automatically (97.63%) — 3884 / 4003 before VERIFY-023 |
| **Timeouts**           | 113 (all documented under VERIFY-010)           |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 3914/4009 with 95 named goals expected (3884/4003 and 119 before VERIFY-023 closed 24 misattributed residuals; see the reading note in VERIFY-010) |
| **MC/DC coverage**     | 100% (76/76 condition outcomes since VERIFY-402; 86.8%, 66/76, before — see MCDC-004) |
| **Line coverage**      | 100% (74/74)                                    |
| **CI artifact**        | `wp-proof-pool` (full per-goal breakdown)       |

> **Correction (2026-10-20, VERIFY-039).** The table and the sections below
> give the baseline's figures and categories, brought up to date at
> VERIFY-023. Since a79b69d the job pins 4042 / 4076 with 34 unproved (first
> run CI #1369, held at CI #1373): arena.h's 33, inherited, and 1 own,
> `pool_init_ensures_part4`, VERIFY-010's Category 2a, whose argument covers
> every conjunct of `pool_invariant`, the division bound
> `capacity <= CANON_USIZE_MAX / object_size` among them. Four of 2a's five
> closed at G5 (528bfa1), which separated a `Pool` from its `Arena`: they
> asked that a field survive stores into the other struct, not arithmetic.
> Categories 2b, 2c and 2d are retired, at VERIFY-036 F2 and F6 and at
> VERIFY-039 G7; three of 2d's four closed with G5's separation, and its last,
> false for an admitted call, at G7. Since G18 (806bdeb) `pool_alloc_zero`,
> `pool_try_alloc` and `pool_try_alloc_zero` state `pool_alloc`'s behaviours,
> the zero variants the slot's bytes, and the 42 goals they add are proved.
> The job's pin comment gives each step.

> **Note (2026-12-29, VERIFY-385): this unit's goals changed.** `pool_reset` and `pool_reset_secure` leave the arena alone, so their goals
> about `arena_reset_to` and `arena_alloc` are gone, and `pool_invariant` asks
> that the arena still hold the region (`end_mark <= arena->offset`). With an
> older Frama-C, 20, and older provers, every goal of the two resets is proved,
> 45 of 45, where 78 of 81 were.
> Its push measured the goals and VERIFY-386 pins them: 4054 / 4087 with 33
> unproved, each inherited. `pool_init`'s division bound, this header's last
> open goal, is proved at x86_64, at the three LP64 models and at LLP64; at the
> seven 32-bit models it runs out of time, as it did.

### Function inventory

pool.h provides a fixed-size object pool carved from a caller-supplied arena —
19 user-facing functions across init, allocation, try variants, indexed
access, reset, query, and byte views. It is the first Canon-C header whose
WP translation unit includes arena.h, so its run is the first to process the
arena → memory → ptr/slice/checked/contract substrate at two transitive hops.

**Group 1 — init (1 function):** `pool_init`. Carries cat 2a's 5
pool_invariant-establishment residuals.

**Group 2 — allocation (2 functions):** `pool_alloc`, `pool_alloc_zero`.
`pool_alloc` carries cat 2b ptr_elem residuals; `pool_alloc_zero` carries
cat 2c (mem_zero call-site) and cat 2d (through-effect) residuals.

**Group 3 — try variants (2 functions):** `pool_try_alloc`,
`pool_try_alloc_zero`. Both 100% proved (no residuals).

**Group 4 — indexed access (2 functions):** `pool_get`, `pool_get_const`.
Both carry cat 2b ptr_elem-cascade residuals.

**Group 5 — reset (2 functions):** `pool_reset`, `pool_reset_secure`. Both
carry cat 2d arena-delegation / reset-wrapper residuals.

**Group 6 — query (8 functions):** `pool_used`, `pool_capacity`,
`pool_remaining`, `pool_is_full`, `pool_is_empty`, `pool_object_size`,
`pool_memory_used`, `pool_memory_reserved`. All eight 100% proved.

**Group 7 — byte views (2 functions):** `pool_as_bytes`,
`pool_reserved_bytes`. Both carry cat 2c bytes_from call-site residuals.

**Type-safe macros — documentation only:** `pool_init_type`,
`pool_alloc_type`, `pool_alloc_type_zero`, `pool_get_type`,
`pool_get_type_const`. Each is an expression, a call of `pool_init`,
`pool_alloc`, `pool_alloc_zero`, `pool_get` or `pool_get_const` with a
size or a cast, and has no function of its own to carry a contract, so it
is documented but not directly WP-verified. (Until VERIFY-258 this note
gave DEFINE_SLICE's reason, that the preprocessor strips ACSL from a
macro body, which VERIFY-025 corrected.) Validation is by unit testing
on a representative type (Vec2 / i32) in `test/core/pool_test.c`.

Of the 19 user-facing functions, **10 are 100% proved** with no residuals:
the 8 query functions plus `pool_try_alloc` and `pool_try_alloc_zero`. The
remaining 9 (`pool_init`, `pool_alloc`, `pool_alloc_zero`, `pool_get`,
`pool_get_const`, `pool_as_bytes`, `pool_reserved_bytes`, `pool_reset`,
`pool_reset_secure`) carry the 24 own residuals across cats 2a/2b/2c/2d.

### What is proved

- **ACSL predicate**: pool.h defines `pool_invariant`, whose load-bearing
  conjunct is `end_mark - base_mark == capacity * object_size` together with
  the arena-validity entailment `arena_invariant(pool->arena)`. Every public
  function that takes a non-NULL Pool carries the invariant (or the
  null-tolerant `pool == \null || pool_invariant(pool)` form). WP proves the
  invariant is established by `pool_init` on success and preserved by
  `pool_reset` / `pool_reset_secure` — the `ensures_part4` arithmetic conjuncts
  are the cat 2a residuals, but the structural invariant (validity, the arena
  entailment) discharges fully, which is the substrate fact MCDC-004 leans on
  to establish the `!pool->arena` unreachability.

- **Functional correctness with complete behavior splits**: `pool_init`,
  `pool_alloc`, `pool_get`, `pool_get_const`, and the reset functions carry
  `complete` and `disjoint` behavior splits over their NULL / full / OOB /
  success cases. The query functions carry `null_pool` / `non_null` two-way
  splits.

- **Indexed-access bounds**: when `pool_get` / `pool_get_const` succeed, the
  returned slot satisfies `\valid` over the object's byte range. The
  `in_bounds_ensures_part4` validity conjuncts are the cat 2b residuals (the
  ptr_elem uintptr_t round-trip). The runtime `require_msg` region check is
  NOT a backstop for them: it is compiled out by `-DCANON_NO_REQUIRE`, the
  configuration WP runs under, and it sits in `pool_get` rather than in the
  function carrying the goal. See the corrected argument in VERIFY-010
  cat 2b.

- **Absence of runtime errors** (`-wp-rte`): WP proves no execution of any
  annotated function can trigger signed overflow, division by zero, invalid
  shifts, null dereference, or out-of-bounds access through the void* → u8*
  casts in the slot computation and byte views.

- **Side-effect bounding**: mutating functions specify `assigns *pool;` (and
  the arena region for the reset/secure wrappers); read-only functions specify
  `assigns \nothing;`. WP discharges the assigns clauses fully except for the
  cat 2c/2d wrapper-delegation residuals where the parent's clause is itself
  partially unproved.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 77               | (structural)      |
| Unreachable    | 80               | (structural)      |
| Qed (internal) | 3201             | 0.67ms–63ms       |
| Alt-Ergo 2.6.3 | 395              | 16ms–908ms        |
| CVC5 1.2.1     | 10               | 81ms              |
| Z3 4.15.2      | 26               | 13ms–1s           |
| Timeout        | 110              | >120s             |
| Unknown        | 3                | (solver gave up)  |
| **Total**      | **3789 / 3902**  |                   |

The proved total breaks down as 77 Terminating + 80 Unreachable (structural)
+ 3201 Qed + 395 Alt-Ergo + 10 CVC5 + 26 Z3 = 3789. CVC5's 10 closures confirm
the triple-prover claim holds for pool.h: those goals were closed by neither
Alt-Ergo nor Z3. The full per-goal breakdown is recorded in the `wp-proof-pool`
CI artifact.

The CI wrapper sums Timeout + Unknown + Failed (110 + 3 + 0 = 113) because WP
may reclassify the same goal between Timeout and Unknown across runs depending
on solver heuristics; what matters is that the goal is not proved.

### Timeout goals (113)

All 113 are documented as triple-prover-resistant. They split into 89
inherited from substrate and 24 pool.h-own.

The **89 inherited** goals are byte-identical to arena.h's full residual
surface (VERIFY-009's 43 inherited from substrate + 46 arena.h-own). pool.h is
the first header to include arena.h in WP scope, so arena.h's own residuals
re-emerge here unchanged alongside the deeper substrate — every inherited goal
name matches an already-documented goal from VERIFY-002, VERIFY-006,
VERIFY-007, VERIFY-008, or VERIFY-009.

The **24 pool.h-own** residuals split into four categories:

**Category 2a — pool_invariant postcondition arithmetic at pool_init (5):**
`pool_init_ensures{,_2,_3}_part4`, `pool_init_ensures_4_part3`, and
`pool_init_call_arena_alloc_requires`. To discharge `pool_invariant`'s
`end_mark - base_mark == capacity * object_size` conjunct, WP must carry the
offset arithmetic across `arena_alloc`'s empty `nonnull` boundary and discharge
the nonlinear `capacity * object_size` product. Same class as ptr.h's
`align_up_ensures` (VERIFY-006 cat 2) and arena.h's `fits_ensures`
(VERIFY-009 cat 2b). The three `ensures_part4` goals are flagged
LIMITATION-SUSPECTED — their classification as pure WP-limitation versus an
over-strong invariant conjunct is pending a manual review (see VERIFY-010).

**Category 2b — ptr_elem cascade in pool_alloc / pool_get / pool_get_const
(6):** `pool_alloc_assert_rte_mem_access`, `pool_alloc_call_ptr_elem_requires`,
`pool_get_call_ptr_elem_requires`, `pool_get_in_bounds_ensures_part4`,
`pool_get_const_call_ptr_elem_const_requires`,
`pool_get_const_in_bounds_ensures_part4`. Each computes a slot via
`ptr_offset` → `ptr_elem`; WP cannot reconstruct ptr_elem's preconditions or
the `\result != \null` ensures through ptr.h's empty `nonnull` behaviors. The
VERIFY-006 empty-`nonnull` cascade re-emerging at pool.h's call sites.

**Category 2c — bytes_from / mem_zero call-sites (5):**
`pool_alloc_zero_call_mem_zero_requires`,
`pool_as_bytes_call_bytes_from_requires{,_2}`,
`pool_reserved_bytes_call_bytes_from_requires{,_2}`. Same root cause as
VERIFY-009 cat 2d (arena_free_bytes → bytes_from) and VERIFY-008: the
`ptr_offset` empty `nonnull` boundary leaves WP without the substrate facts to
reconstruct bytes_from's / mem_zero's preconditions.

**Category 2d — arena delegation + reset wrapper assigns/ensures (8):**
`pool_alloc_zero_assigns_normal_part3`,
`pool_reset_call_arena_reset_to_requires_2`,
`pool_reset_call_arena_alloc_requires`, `pool_reset_reset_ensures{,_2}_part3`,
`pool_reset_secure_assigns_{exit,normal}_part6`,
`pool_reset_secure_call_mem_secure_zero_requires`. All eight chain through
cats 2a/2b/2c via wrapper delegation, structurally identical to arena.h's
cat 2c. If cats 2a–2c close, cat 2d closes with them.

Full goal list, per-category manual proof arguments, and the two-hop
inheritance trace: see VERIFY-010 in `docs/deviations.md`. The CI artifact
`wp-proof-pool` contains the verbatim WP output for auditor inspection.

### MCDC-004 cross-reference (no closure check in this wrapper)

> **Correction (2026-12-31, VERIFY-402).** A `Pool` that `pool_init` has not made
> has no arena, and that is what the check is for. The contracts exclude it, so
> no proof says anything of it; the tests pass one, and `pool.h` is at 76 of 76.

MCDC-004 documents 6 of pool.h's 68 condition outcomes as unreachable: the
`!pool->arena` middle subcondition of the defensive `if (!pool || !pool->arena
|| ...)` guard in `pool_get` (435), `pool_get_const` (464), `pool_as_bytes`
(541), `pool_reserved_bytes` (557), `pool_reset` (597), and `pool_reset_secure`
(644). A valid pool always has a valid arena (`pool_invariant` entails
`arena_invariant(pool->arena)`), and no public path constructs a pool with a
NULL arena, so the outcome cannot fire.

Like arena.h's MCDC-003, pool.h's WP step does *not* include an MCDC-closure
diagnostic of the slice.h MCDC-002 "0/N functions in residuals" shape. The
reason: the residual-bearing functions (`pool_init`, `pool_alloc`, `pool_get`,
`pool_get_const`) overlap with the unreachable-branch functions, so "function
absent from residuals" is the wrong predicate — `pool_get` / `pool_get_const`
appear in the residual list under cat 2b (the ptr_elem cascade on the success
path) while their `!pool->arena` defensive branch is separately discharged as
unreachable. Cross-stream MCDC evidence is provided by the per-line gcov debug
step in the coverage job, cross-referenced against WP's `Unreachable` count.

pool.h's gcov-measured MC/DC was 61/68 (89.7%) at the b2644ba baseline (four
gap-closure tests) and reached the documented 62/68 (91.2%) ceiling at CI #974
(98de378), which added `test_init_arena_alloc_fails_after_guard` to close the
line-309 reachable gap. See MCDC-004 for the closure history.

### WP memory model note

pool.h uses `-wp-model Typed+Cast` for the same reason as compare.h, ptr.h,
slice.h, memory.h, and arena.h: pool.h performs void* → u8* casts in the slot
computation (`ptr_offset` / `ptr_elem` over the reserved region) and in the
byte views (`pool_as_bytes`, `pool_reserved_bytes`). The default `Typed` model
rejects these casts and every RTE mem_access goal becomes unprovable.
Soundness argument identical to VERIFY-005 through VERIFY-009: callers supply
correctly-typed pointers, and the casts preserve the referenced byte range.

### ACSL contract conventions

- `pool_invariant` is the central named predicate. Every public function that
  takes a non-NULL Pool carries `requires pool_invariant(pool);` (or the
  null-tolerant disjunctive form for the query/byte-view functions). The
  invariant entails `arena_invariant(pool->arena)`, which is what discharges
  the `!pool->arena` defensive branches as unreachable (MCDC-004).

- The reservation size is computed through `checked_mul` (checked.h's verified
  primitive) rather than inline `object_size * capacity`, so pool_init inherits
  the VERIFY-002 overflow residual rather than minting a pool-specific one
  (counted in the inherited table, via the mem_alloc_array_checked class).

- `pool_init` carries a three-stage failure ladder: object-size alignment
  overflow, reservation-size `checked_mul` overflow, and the post-`arena_alloc`
  NULL guard (line 309). The third is reachable from an unaligned arena offset
  — see MCDC-004's line-309 closure — and is exercised by
  `test_init_arena_alloc_fails_after_guard`.

- All 19 functions specify `assigns` correctly: `*pool` (plus the arena region
  for the reset/secure wrappers) for mutating functions, `\nothing` for the
  query and byte-view functions. Macro-generated typed allocators are
  documented but not directly verified, being expressions over these
  functions ("Type-safe macros", above; VERIFY-258).

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: Same as the other verified headers — compiles
  `require_msg` runtime NULL checks away; ACSL `requires` clauses provide the
  static guarantees.

- **`-DNDEBUG`**: Standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/pool.h
```

Expected output: `Proved goals: 3384 / 3415` with 31 unproved goals, the pin
since VERIFY-428 (`3360 / 3391` since VERIFY-413; `3240 / 3271` since VERIFY-407; `3232 / 3263` since VERIFY-400; `3111 / 3142` since VERIFY-399; `4096 / 4129` since VERIFY-396; `4058 / 4091` since VERIFY-390; `4054 / 4087` since VERIFY-386; `4084 / 4118` with 34 since VERIFY-376; `4072 / 4106` since VERIFY-363; `4067 / 4101` before it, with the same 34), itself the pin
since VERIFY-059 (`4055 / 4089` since VERIFY-058;
`4036 / 4070` since the VERIFY-008 overlap fix, CI #1380;
`4042 / 4076` since VERIFY-039
G18, `3914 / 4009` with 95 at VERIFY-023, `3884 / 4003` and 119 before it).
(The Timeout/Unknown split varies run to run; only the union is pinned.)
pool.h is the first header whose WP run processes a
two-hop transitive include (pool.h → arena.h → memory.h → ptr/slice/checked/
contract); the 4003 reflects the full translation unit. The 91 inherited
goals are byte-identical to arena.h's full residual surface (see VERIFY-010's
inherited-residuals table); the 24 own goals split across cats 2a (5) / 2b (6)
/ 2c (5) / 2d (8).

---

## core/region.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented timeouts)             |
| **Baseline commit**    | c9172fc (Canon-C CI #992)                       |
| **Proof obligations**  | 3592 / 3698 discharged automatically (97.13%) — 3578 / 3692 before VERIFY-023 |
| **Unproved**           | 112 (all documented under VERIFY-011)           |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-model Typed+Cast -wp-split -wp-timeout 120` |
| **CI enforcement**     | Yes — 3592/3698 with 106 named goals expected (3578/3692 and 114 before VERIFY-023; the 8 closed are arena's, inherited) |
| **MC/DC coverage**     | 100% (24/24 condition outcomes since VERIFY-402; 95.8%, 23/24, before — see MCDC-005) |
| **Line coverage**      | 100% (45/45)                                    |
| **CI artifact**        | `wp-proof-region` (full per-goal breakdown)     |

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** The table and the
> sections below give the baseline's figures and readings, brought up to date
> at VERIFY-023. Since 9d35881 the job pins 3691 / 3730 with 39 unproved, each
> named in its roll-call (first run CI #1372, held at CI #1373, the job in
> 36m 34s): arena.h's 33, inherited, and 6 own, each true for every admitted
> call. Of the 23 own below, 17 closed at G19's and G20's repair (642ad8a),
> and fourteen of those had not held for every admitted call.
>
> - Category 1: `region_end`'s frame omitted the `Arena` it resets, and its
>   loop's frame the store to `h`, each false for every call of a kind; and
>   eleven goals claimed, for every hook, what only some hooks give:
>   termination, no exit, the hook's writes within the frame, a valid function
>   pointer, and facts the code needs after a hook that one which loops,
>   exits, writes another object or frees the `Region`'s storage breaks.
> - Category 2: nothing separated a `Region` from its `Arena`, so three
>   mutators' stores could reach the `Arena` and falsify the invariant.
>
> Since 642ad8a `region_invariant` separates the two, and
> `region_attach_arena` requires it. `region_end` claims termination, no exit
> and its frame, which names the saved `Arena`, only where no hook is called,
> and requires each hook below the count to be a valid function and to keep
> `region_hook_rule`, a predicate with no definition whose meaning is its
> comment in `core/region.h`: a hook leaves the `Region`'s storage in place
> and the attached `Arena` meeting `arena_invariant`, leaves the slots below
> its own as they were or with a null `fn`, and does not call `region_end` on
> its `Region`. The six left are filed by name: the check that a hook is a
> valid function and the slot's two stores after a hook, which no verifier
> proves without the rule, under VERIFY-039's block on what a hook keeps,
> specification-bound; the loop's first invariant and its variant after a
> hook, which read `i`, which WP loses across the call, VERIFY-011's
> Category 1; and `region_begin`'s invariant after its store of a compound
> literal, its Category 2. Ten goals WP proves read, after a hook, storage a
> hook could reach, and are proved on WP's assumption that the hook's writes
> and frees do not reach it; the rule and the separation are what keep them
> off, as VERIFY-039's proved-goal block on the goals a hook's writes could
> reach files them.

### Enforcement status

region.h's WP run is **enforced** (as of CI #1022): the `frama-c-region`
CI step fails the build on any deviation from 3592/3698 proved or 106 (3578/3692 and 114 before VERIFY-023)
unproved, and additionally roll-calls all 23 own goals plus a
representative inherited sample by name. It was promoted from report-only
once the residual set proved name-stable across the VERIFY-012
initialization closures: those 14 goals left the inherited surface (126 →
112) without disturbing the 23 region-own goals, and the 19 region_end
`-wp-split` fragments near the 120s boundary all reproduce by name. The
job runs ~1h40m in its own isolated runner with `timeout-minutes: 350`
headroom. See VERIFY-011 for the full rationale.

> **Note (2026-12-29, VERIFY-385): this unit's goals changed.** `region_end` takes each hook off the list before it calls it, so its loop
> reads `num_hooks` and not a counter of its own. What it leaves unproved is of
> the kind it was: the function pointer, which WP cannot check, and what the
> loop's invariants and variant say after a call that WP knows nothing of.
> Its push measured the goals and VERIFY-386 pins them: 3731 / 3768 with 37
> unproved, 33 inherited and 4 its own. The two that went are the stores into
> the hook's slot after the call.
>
> **Note (2026-12-30, VERIFY-394): the loop's variant is proved.** Its decrease
> was one of the 4: a hook may register another, and the loop's count is then no
> less. `region_end` claims to end only where it calls no hook, and WP's option
> `-wp-variant-with-terminates` asks for the decrease there alone, as ACSL has it
> of a loop whose function states when it ends. WP proves it, by each prover
> alone (measured by VERIFY-387's probe): 3736 / 3772 with 36 unproved, 3 its own.
> The unit's other loops are in functions that claim to end always, for which the
> option changes nothing.

### Function inventory

region.h provides stack-allocated lifetime tokens — 12 user-facing
non-macro functions across lifecycle, arena attachment, hook
registration, parent tracking, inspection, and lifetime assertions.

**Group 1 — lifecycle (2 functions):** `region_begin`, `region_end`.
`region_end` carries category 1's 19 opaque-hook-dispatch residuals;
`region_begin` carries one category 2 invariant-composition residual.

**Group 2 — arena attachment (1 function):** `region_attach_arena`.
One category 2 residual.

**Group 3 — hook registration (1 function):** `region_register`. One
category 2 residual.

**Group 4 — parent tracking (1 function, under
`!CANON_NO_REGION_PARENT`):** `region_set_parent`. One category 2
residual.

**Group 5 — inspection (4 functions):** `region_id`, `region_is_open`,
`region_has_parent`, `region_hook_count`. All 100% proved.

**Group 6 — lifetime assertions (3 functions):** `region_assert_open`,
`region_assert_borrow_valid`, `lifetime_assert_valid`. All 100% proved.

Of the 12 functions, **7 are 100% proved** (the 4 inspection functions
plus the 3 assertion functions). The remaining 5 (`region_begin`,
`region_end`, `region_attach_arena`, `region_register`,
`region_set_parent`) carry the 23 own residuals.

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** Since 642ad8a
> `region_end` carries five of the six own residuals and `region_begin` one.
> `region_attach_arena`, `region_register` and `region_set_parent` are proved,
> their invariants from G20's separation: ten of the twelve functions carry
> none.

### What is proved

- **ACSL predicate**: region.h defines `region_invariant(r)` —
  `\valid(r) && 0 <= num_hooks <= REGION_MAX_CLEANUP && (arena == \null
  || arena_invariant(arena))` — composing arena.h's invariant for the
  optional attached arena. Every function taking a live Region carries
  it as precondition; mutators re-establish it (the category 2
  residuals are the arena_invariant-composition weight on this
  re-establishment).
- **Functional correctness with complete behavior splits**:
  `region_register` (full/has_space), `region_id`, `region_hook_count`
  (null/nonnull) carry `complete` and `disjoint` behavior splits, fully
  proved.
- **Absence of runtime errors** (`-wp-rte`): proved for all functions
  except the region_end opaque-call obligations (VERIFY-011 cat 1,
  including the `\valid_function` RTE check WP reports as
  not-yet-implemented).
- **Side-effect bounding**: region_end declares `assigns *r`; the
  structural postconditions are re-established by unconditional writes
  after the hook loop (see OWN-003). Read-only functions specify
  `assigns \nothing`.

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** The category 2 goals
> were not the weight of composing `arena_invariant`: nothing separated a
> `Region` from its `Arena`, so a mutator's store could reach the `Arena` and
> the invariant be false after it. `region_end`'s `assigns *r` was false for
> every call with an `Arena` attached that does not lie wholly within the
> `Region`, as `arena_reset` writes it, and the writes after the loop
> re-establish the postconditions only for a hook that leaves the `Region`'s
> storage in place, which no clause required. See the note under the summary
> for what `region_end` states since 642ad8a; its run-time checks are proved
> but the check that a hook is a valid function and the slot's two stores
> after a hook.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 80               | (structural)      |
| Unreachable    | 83               | (structural)      |
| Qed (internal) | 2988             | 0.62ms–35ms       |
| Alt-Ergo 2.6.3 | 352              | 16ms–295ms        |
| CVC5 1.2.1     | 9                | 74ms–88ms         |
| Z3 4.15.2      | 19               | 13ms–61ms         |
| Timeout        | 107              | >120s             |
| Unknown        | 5                | (solver gave up)  |
| **Total**      | **3531 / 3643**  |                   |

CVC5's 9 closures confirm the triple-prover claim holds for region.h.
The CI wrapper sums Timeout + Unknown + Failed (107 + 5 + 0 = 112).

### Unproved goals (112)

89 inherited from substrate (byte-identical to arena.h's full residual
surface) + 23 region.h-own in two categories: 19 region_end
opaque-hook-dispatch residuals (category 1) and 4 region_invariant
re-establishment residuals on the trivial mutators (category 2). Full
goal list, inheritance table, manual proof arguments, and the WP warning
text quoted as evidence: see VERIFY-011 in `docs/deviations.md`. The
architectural decision behind category 1 is OWN-003.

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** 39 since 642ad8a:
> arena.h's 33 and 6 own, two of them in category 1, one in category 2 and
> three under VERIFY-039's block on what a hook keeps. See the note under the
> summary.

### MCDC-005 cross-reference

region.h's single uncovered condition outcome is the `if (h->fn != NULL)` FALSE
branch in region_end (line 496), API-unreachable because
region_register enforces `fn != NULL` and the dispatch loop visits only
filled slots. 95.5% (21/22) is the achievable ceiling. See MCDC-005.

> **Correction (2026-10-20, VERIFY-039 G20).** The false side is not
> unreachable through the API. No clause states that every slot below the
> count holds a hook, and a hook may leave a slot below its own with a null
> `fn`, as one that re-opens its own `Region` with `region_begin` does; calls
> that each meet their contracts reach the guard's false side by either route
> (`tools/probes/verify-039/p_region_arena.c`, its fifth and sixth cases), and
> both stay within the contracts since 642ad8a. No goal states the outcome
> dead. 21/22 is the tests' ceiling, not the API's.
>
> **Covered (2026-12-31, VERIFY-402).** The test has a hook that takes the one below
> it off the list, and `region.h` is at 24 of 24.

### WP memory model note

region.h uses `-wp-model Typed+Cast` for the same reason as the rest of
the core/ stack: it composes arena.h (and transitively memory.h, ptr.h,
slice.h), whose void* → u8* casts require the model. Soundness argument
identical to VERIFY-005 through VERIFY-010.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg` runtime checks away;
  ACSL `requires` clauses provide the static guarantees.
- **`-DNDEBUG`**: standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -wp-variant-with-terminates \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  core/region.h
```

Expected output: `Proved goals: 3045 / 3079` with 34 unproved goals, the pin
since VERIFY-428 (`3021 / 3055` since VERIFY-413; `2910 / 2944` since VERIFY-400; `2789 / 2823` since VERIFY-399; `3774 / 3810` since VERIFY-396; `3736 / 3772` since VERIFY-394; `3735 / 3772` with 37 since VERIFY-390; `3731 / 3768` since VERIFY-386; `3717 / 3756` with 39 since VERIFY-376; `3705 / 3744` since VERIFY-059; `3693 / 3732` since VERIFY-058;
`3685 / 3724` since the VERIFY-008 overlap fix, CI #1380;
`3691 / 3730` since VERIFY-039
G19 and G20, `3592 / 3698` with 106 at VERIFY-023, `3578 / 3692` and 114
before it).
(The Timeout/Unknown split varies run to run; only the union is pinned.)
region.h's WP run processes a two-hop
transitive include (region.h → arena.h → memory.h → ...); the 91
inherited goals are byte-identical to arena.h's full residual surface;
the 23 own goals split across category 1 (19) / category 2 (4).

---


## semantics/error.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Fully verified — 100% automatic                |
| **Baseline commit**    | ca9732d (Canon-C CI #1036)                      |
| **Functions**          | 4 of 4 annotated and proved                    |
| **Proof obligations**  | 67 / 67 discharged automatically (100%) since VERIFY-173; 65 / 65 before |
| **Residuals**          | 0                                               |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120` (default Typed model) |
| **CI enforcement**     | Yes — 67/67 required, 0 unproved allowed        |
| **MC/DC coverage**     | 100% (4/4 condition outcomes)                   |
| **CI artifact**        | `wp-proof-error` (full per-goal breakdown)      |

> **Note (2026-10-30, VERIFY-046 A1).** `error_in_range` now compares
> through a local `int`. Under `-fshort-enums`, arm-none-eabi's default,
> `Error` is `unsigned char`, and GCC's `-Wtype-limits` failed every
> translation unit that included this header. The contract is unchanged, and
> the per-property goal counts are identical (measured locally); the pin
> holds at 65 / 65.

> **Note (2026-12-03, VERIFY-173).** `ERR_EMPTY` (104) is new, for a
> container that holds no element to take or read (issue #11), and
> `error_message` has a case for it, its 23rd return. Under `-wp-split` its
> postcondition and its frame each have a part per path to the return
> (VERIFY-034's rule), so the unit gains two goals, both proved: the pin
> VERIFY-173 predicts is 67 / 67, Alt-Ergo 23 and Qed 36. The prover
> breakdown below is CI #1154's snapshot, at 22 returns.

error.h is the first verified header of the semantics/ layer and the
first header since compare.h (VERIFY-005) to prove fully automatically
with zero residuals. It is also the first verified header to use the
default `Typed` memory model rather than `Typed+Cast`: error.h contains
no `void*` casts, so the cast-aware model is unnecessary.

### Function inventory

error.h provides a flat `Error` enum plus four pure functions:

- `error_message` — switch-based lookup returning a static string
  literal; never NULL.
- `error_is_ok` — true iff `e == ERR_OK`.
- `error_in_range` — true iff `(int)e` is in `[ERR_OK, ERR_COUNT)`.
- `error_code` — returns `(int)e`.

All four are `static inline`, take an `Error` by value, and carry
`assigns \nothing`. There are no macro-templated surfaces, so the whole
public API is directly WP-verified (no documentation-only macro family).

### What is proved

- **Never-NULL message lookup**: `error_message` carries
  `ensures \result != \null;`. The `switch` is total — every named case
  plus the `default:` arm returns a string literal — so WP proves the
  postcondition for every input including gap values and out-of-range
  casts (e.g. `(Error)(-1)`, `(Error)9999`).

- **Exact-value predicate postconditions**: `error_is_ok` proves
  `\result <==> (e == ERR_OK)`; `error_in_range` proves
  `\result <==> ((int)e >= (int)ERR_OK && (int)e < (int)ERR_COUNT)`;
  `error_code` proves `\result == (int)e`. The casts in the ACSL mirror
  the casts in the C bodies, so WP reasons about the int-backed enum
  directly without an enum/representation bridge.

- **Absence of runtime errors** (`-wp-rte`): proved for all four
  functions.

- **Side-effect bounding**: all four specify `assigns \nothing;`.

### Spec-strength note (error_message)

`error_message`'s postcondition is the weak `\result != \null`, which is
exactly what the public contract guarantees ("Never returns NULL"). It
does **not** assert `valid_read_string(\result)`. Asserting full string
validity would cross the same libc `strlen`/`valid_string` reasoning
boundary documented in VERIFY-007 category 2 (`str_from_cstr`'s omitted
`valid_string` precondition). Keeping the spec weak holds error.h at 0
residuals while still proving the property callers depend on.

### Prover breakdown

*Prover attribution below is a snapshot of the CI #1154 run and is not
ratcheted: it moves run to run even when the residual set does not
(VERIFY-009-W records Alt-Ergo 325 -> 347 and Z3 29 -> 12 across three
runs with an identical 91-name set). The pinned quantities are the
proved-goal line and the residual set, given above.*


| Category       | Goals discharged | Typical time      |
|----------------|------------------|--------------------|
| Terminating    | 4                | (structural)      |
| Unreachable    | 4                | (structural)      |
| Qed (internal) | 35               | 0.5ms-4ms         |
| Alt-Ergo 2.6.3 | 22               | 25ms-43ms         |
| **Total**      | **65 / 65**      |                    |

Z3 4.15.2 and CVC5 1.2.1 are available in the prover chain but are not
reached — every goal closes at Qed or Alt-Ergo. This is expected for a
header this simple and is not a triple-prover degradation; the error.h
CI wrapper omits the CVC5-presence check that the `Typed+Cast` headers
carry, precisely because error.h's goals close before the heavier
provers are invoked. The four `Terminating` and four `Unreachable`
goals are WP's structural proofs (one termination proof per function;
the dead-code-after-`return` obligations the `switch` generates,
including the `default:` and explicit `case ERR_COUNT:` arms).

### Advisory — pedantic-assigns

WP emits one advisory on `error_message`:

```
[wp:pedantic-assigns] semantics/error.h: Warning:
  No 'assigns \result \from ...' specification for function
  'error_message' returning pointer type.
```

This is advisory, **not a residual** — the header proves 67/67 with the
warning present. It is the same WP pedantry about pointer-returning
functions already noted for ptr.h and slice.h (`bytes_at`, the align
functions): `assigns \nothing` does not specify the provenance (`\from`)
of the returned pointer. Consistent with that precedent, the advisory is
accepted as-is and not silenced.

### MC/DC note

error.h's MC/DC is trivially 100%: the three predicate functions are
single-expression, and `error_message`'s switch is fully exercised by
`test/semantics/error_test.c` (every named case, ERR_COUNT, gap values,
and out-of-range casts). There are no defensive or
type-invariant-unreachable branches, so no MCDC-NNN entry is warranted —
error.h is the header that demonstrates the MC/DC machinery correctly
produces "nothing to document" when nothing is unreachable.

### Composable-verification note

error.h includes only `core/primitives/types.h` (type definitions only,
no proof obligations of its own), so it inherits zero residuals. This is
the trivial base case of the composability thesis at the bottom of a new
layer — there is nothing upstream in semantics/ yet to inherit from. It
establishes the layer's zero baseline against which the next semantics/
headers (option, then Result, borrow, diag) are measured for
inherited-vs-own residuals. option (the next module, VERIFY-014) inherits
exactly 2 residuals from contract.h and adds 32 of its own — the first
non-trivial data point in the semantics/ layer. (So when enforced; since
VERIFY-039 G11 and G14 option inherits none and pins 6 of its own, the
run-time checks on its callbacks' pointers.)

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: consistent with the other verified headers.
  error.h itself contains no `require_msg` calls, so the flag is inert
  here, but it is passed for CI uniformity.
- **`-DNDEBUG`**: standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I semantics \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  semantics/error.h
```

Expected output: `Proved goals: 67 / 67` with 0 unproved goals (65 / 65
before VERIFY-173).


---

## semantics/option (driver-verified)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — driver-verified |
| **Baseline commit**    | e2d908d (Canon-C CI #1067, enforced); report-only first at 83cfb16 (CI #1065) |
| **Functions**          | 16 of 16 generated functions annotated and proved |
| **Proof obligations**  | 189 / 223 discharged automatically (84.75%)     |
| **Unproved**           | 34 (2 inherited + 32 own; all documented under VERIFY-014) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120` (default Typed model) |
| **CI enforcement**     | Yes — 189/223 with 34 named goals expected (enforced as of CI #1067) |
| **MC/DC coverage**     | 100% (32/32 condition outcomes since VERIFY-402; 96.7%, 29/30, before — see MCDC-006) |
| **CI artifact**        | `wp-proof-option` (full per-goal breakdown)     |

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** The table and the
> sections below give the figures and readings of enforcement. Since 767a151
> the job pins 222 / 228 with 6 unproved (first run CI #1368, held at
> CI #1373); from G11's repair of the driver (a4f8f5f, CI #1361) it pinned
> 222 / 230 with 8. The 32 own residuals were not a verifier feature gap. The
> combinators' contracts required nothing of the callback's pointer, and
> claimed, by an empty frame and by WP 29's default clauses, that every call
> terminates, does not exit and writes nothing; a callback that is not a valid
> function, loops, exits or writes falsifies each claim
> (`tools/probes/verify-039/p_combinator_callback.c`), and no verifier proves
> a claim that an admitted call falsifies. Since a4f8f5f each combinator
> requires a valid function where it calls one, and claims termination, no
> exit and an empty frame only where it calls none: 26 goals closed, and 7
> were added, all proved. The six left are the run-time checks that the
> pointer is a valid function, true for every admitted call and unproved
> because WP 29 does not implement `\valid_function`, filed by name under
> VERIFY-014's block. The inherited handler pair was false as written and
> closed at G14 (c9ac146).

option is the **first driver-verified** Canon-C module and the first
**Shape-B** (expression-macro-bodied) module verified. Its functions
exist only as `IMPL_OPTION_*` macro bodies until instantiated, so WP is
pointed not at a shipped header but at
`vmacros/vdrivers/option_verify.h`, which instantiates the real shipped
macros at `CANON_OPTION(int)` and attaches ACSL contracts to the concrete
generated prototypes (see `docs/vmacros.md` for the driver mechanism). It
is the second semantics/ module verified (after error.h, VERIFY-013) and
the first semantics/ module to carry residuals — error.h proved 65/65
clean.

Like error.h, option uses the default `Typed` memory model rather than
`Typed+Cast`: the by-value tagged struct `{ bool has_value; T value; }`
performs no `void*` casts, so the cast-aware model is unnecessary. The
option CI wrapper omits the CVC5-presence check the `Typed+Cast` headers
carry, for the same reason error.h's does.

### Function inventory

`CANON_OPTION(int)` generates 16 `option_int_*` functions, all annotated
and verified:

**Non-combinator (10 functions, all 100% proved):** `some`, `none`,
`is_some`, `is_none`, `get`, `unwrap`, `unwrap_or`, `expect`, `replace`,
`take`. These carry no residuals — their structural postconditions (the
result's `has_value` / `value` relationship to the inputs) discharge
fully.

**Combinators (6 functions, carry all 32 own residuals):** `map`,
`and_then`, `filter`, `combine_with` (6 residuals each = 24); `or_else`,
`eq` (4 residuals each = 8). Each dispatches a caller-supplied function
pointer.

### What is proved

- **Structural correctness**: every function's result `has_value` /
  `value` relationship to its inputs is proved for all inputs consistent
  with the preconditions, including for the combinators (the structural
  postconditions discharge; only the opaque-callee obligations remain —
  see below).
- **Absence of runtime errors** (`-wp-rte`): proved for all
  non-combinator functions and for the non-opaque-call surface of the
  combinators.
- **Side-effect bounding**: `assigns` clauses discharge fully except on
  the combinators, where the opaque callee's frame cannot be bounded
  (the function-pointer-dispatch `assigns` residuals below).

WP discharges 189 of the 223 obligations automatically — the majority at
Qed, the remainder at Alt-Ergo. As with error.h, this is a small
default-`Typed` run and Z3/CVC5 are available but not reached; the 34
residuals are feature-gap goals (see below), not goals the heavier
provers would close. The full per-goal breakdown is in the
`wp-proof-option` CI artifact.

### Residual goals (34)

All 34 are documented under VERIFY-014. They split into 2 inherited and
32 own.

**Inherited from contract.h (2):**
`typed_contract_default_handler_terminates`,
`typed_contract_default_handler_loop_invariant_established` — option is
the first semantics/ module to inherit the contract.h handler
non-termination pair (VERIFY-006 cat 4), reached through `expect`'s
`CANON_INVOKE_HANDLER_` path. Note the goal-name prefix is
`typed_contract_default_handler_*` (the non-`_cast` form), because option
runs under the default `Typed` model — the same two goals as VERIFY-006
category 4, re-emitted in the option run under the Typed prefix.

**option-own — combinator function-pointer dispatch (32):** each of the
six combinators dispatches a caller-supplied function pointer (`f`,
`pred`, `combine`, `fallback`, `eq`) for which no `calls` clause can
exist — the callee is arbitrary by design. WP reports the boundary
during the run:

~~~
[wp] vmacros/vdrivers/option_verify.h:283: Warning:
  Unknown callee, considering non-terminating call
[wp] vmacros/vdrivers/option_verify.h:283: Warning:
  \valid_function not yet implemented
  (rte: function_pointer: \valid_function(f))
~~~

Because WP cannot rule out that an opaque callee fails to terminate or
writes through an aliasing pointer, it cannot discharge the combinators'
`terminates`, `exits`, `assigns`, and `assert_rte_function_pointer`
goals. The per-function residuals are the `_terminates_partN`,
`_exits_partN`, `_assigns_{normal,exit}_partN`, and
`_assert_rte_function_pointer` fragments visible in the WP log. This is
the same root cause and the same class of residual as region_end's
opaque-hook dispatch (VERIFY-011 category 1 / OWN-003) — different
surface (six combinators vs one teardown loop), identical limitation: no
`calls` clause for an arbitrary callee, plus `\valid_function`
unimplemented in Frama-C 29. It is a verifier feature gap, not a
prover-strength residual — additional solver power would not close it.

> **Correction (2026-10-20, VERIFY-039 G11, G14 and G19).** The reading above
> does not hold. What failed was the contracts' claims, not the verifier: a
> contract that claims termination, no exit and an empty frame for every
> callback is false for a callback that loops, exits or writes, and its
> `\valid_function` check for a pointer that is not a valid function, whatever
> a verifier implements. `region_end`'s hooks were the same class, and G19
> repaired them alike. The handler's pair was false too, its invariant
> `\false` and its termination left to the default (G14). The note under the
> summary gives the repair and the six goals left.

Full goal list and per-combinator manual-proof arguments: see VERIFY-014
in `docs/deviations.md`.

### MCDC-006 cross-reference

> **Correction (2026-12-31, VERIFY-402).** The branch is reachable in every build: a
> contract handler may leave by `longjmp`, and the cover TU has one that does.
> `option_cover.c` is at 32 of 32. WP's message says what its model of a handler
> is, a loop without end, not that nothing gets there.

option's single uncovered MC/DC outcome — `option_int_expect`'s
`has_value` FALSE (panic-on-absent) branch — is cross-confirmed by this
run: WP reports `Missing decreases clause on recursive function
option_int_expect, call must be unreachable`, modelling the panic
handler's call as a non-terminating recursive call it treats as
unreachable. gcov measures the same branch as not-executed under
`-DCANON_NO_REQUIRE`. 96.7% (29/30) is the achievable ceiling; the
condition set is measured through `vmacros/coverage/option_cover.c` (the
paired cover TU, see MCDC-006), which re-instantiates the same
`CANON_OPTION(int)` outside `test/` so the generated conditions survive
the coverage filter. WP and gcov point at the same branch from opposite
directions — proof unreachability and source non-execution.

### Driver mechanism note

option is the first module where WP runs over a *driver* rather than a
shipped header. The driver `vmacros/vdrivers/option_verify.h` does three
things: (1) `#include`s the shipped `semantics/option/option.h`; (2)
instantiates `CANON_OPTION(int)` so the `IMPL_OPTION_*` macro bodies
expand into concrete `option_int_*` function definitions with real source
locations; (3) attaches ACSL contracts to those concrete prototypes. WP
then verifies the instantiated functions exactly as it would
hand-written ones. This is the same pattern slice.h's section anticipates
for a future `slice_verify.h` (DEFINE_SLICE(i32) outside macro context),
now realized for the first time — and since followed by result (see the
semantics/result section). The remaining Shape-B modules (vec, deque,
fold) will each get their own `*_verify.h` driver following this
template; see `docs/vmacros.md`.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg` runtime checks away;
  ACSL `requires` clauses provide the static guarantees. (The `expect`
  panic path is no `require_msg` and stays: MCDC-006.)
- **`-DNDEBUG`**: standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I semantics \
    -I vmacros \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  vmacros/vdrivers/option_verify.h
```

Expected output: `Proved goals: 222 / 228` with 6 unproved goals, the pin
since VERIFY-039 G14: the run-time checks that a callback is a valid
function (`189 / 223` with 34 when enforced: the 2 contract.h handler
goals + 32 combinator function-pointer-dispatch goals).

---

## semantics/result (driver-verified)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — driver-verified |
| **Baseline commit**    | 6516ae5 (Canon-C CI #1090, enforced); report-only first at b528515 (CI #1089) |
| **Functions**          | 17 of 17 generated functions annotated and proved |
| **Proof obligations**  | 185 / 215 discharged automatically (86.05%)     |
| **Unproved**           | 30 (2 inherited + 28 own; all documented under VERIFY-015) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120` (default Typed model) |
| **CI enforcement**     | Yes — 185/215 with 30 named goals expected (enforced as of CI #1090) |
| **MC/DC coverage**     | 100% (28/28 condition outcomes — see MCDC-007) |
| **CI artifact**        | `wp-proof-result` (full per-goal breakdown)     |

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** The table and the
> sections below give the figures and readings of enforcement. Since 767a151
> the job pins 207 / 213 with 6 unproved (first run CI #1368, held at
> CI #1373); from G11's repair of the driver (068ae6a, CI #1361) it pinned
> 207 / 215 with 8. The 28 own residuals were option's case: the dispatching
> combinators claimed termination, no exit and an empty frame for every
> callback, and required nothing of the pointers, so a callback that loops,
> exits or writes, or a pointer that is not a valid function, falsified them.
> Since 068ae6a each requires a valid function where it calls one and makes
> the three claims only where it calls none: 22 goals closed. The six left are
> the run-time checks on the pointers, `eq`'s two among them, true for every
> admitted call and unproved because WP 29 does not implement
> `\valid_function`, filed by name under VERIFY-015's block. The handler's
> pair closed at G14 (c9ac146).

result is the **second driver-verified** Canon-C module and the second
Shape-B module verified. WP is pointed at
`vmacros/vdrivers/result_verify.h`, which instantiates the real shipped
macros at `CANON_RESULT(int, VErr)` — `VErr` a driver-local enum,
deliberately a distinct type from `int` so the payload union genuinely
carries two member types — and attaches ACSL contracts to the concrete
generated prototypes (see `docs/vmacros.md`). It is also the **first
union-typed module** verified: result's payload is
`union { T ok; E err; } val`, where option's is a plain struct field.
All union-member postconditions proved, subject to the union-model
standing hypothesis documented in VERIFY-015 (WP flags its union-field
reasoning as potentially unsound under type punning; the generated code
never puns — every union read occurs under the `is_ok` value that
selected the write).

Like error.h and option, result uses the default `Typed` memory model
rather than `Typed+Cast`: the by-value tagged struct performs no `void*`
casts. The result CI wrapper omits the CVC5-presence check the
`Typed+Cast` headers carry, for the same reason.

### Function inventory

`CANON_RESULT(int, VErr)` generates 17 `result_int_VErr_*` functions,
all annotated and verified:

**Non-dispatching (12 functions, all 100% proved):** `ok`, `err`,
`is_ok`, `is_err`, `get_ok`, `get_err`, `unwrap_or`, `unwrap`,
`unwrap_err`, `expect`, `and`, `or`. These carry no residuals — their
structural postconditions discharge fully, including `and`/`or`'s
cross-value union-member implications and the eager `and`/`or`
combinators (no function pointers).

**Dispatching combinators (5 functions, carry all 28 own residuals):**
`map`, `map_err` (6 residuals each = 12); `and_then`, `or_else` (4 each
= 8); `eq` (8 — two function pointers, `eq_ok` and `eq_err`, across two
calling branches). Each dispatches at least one caller-supplied function
pointer.

### What is proved

- **Structural correctness**: every function's result `is_ok` /
  active-member relationship to its inputs is proved for all inputs
  consistent with the preconditions — including the union-member
  postconditions on the constructors and passthrough branches, and
  `and`/`or`'s cross-value member equalities. On the dispatching
  combinators the non-calling branch is fully proved; only the
  opaque-callee obligations remain (below).
- **Absence of runtime errors** (`-wp-rte`): proved for all
  non-dispatching functions and for the non-opaque-call surface of the
  combinators.
- **Side-effect bounding**: `assigns` clauses discharge fully except on
  the dispatching combinators, where the opaque callee's frame cannot
  be bounded.
- **Panic-surface note**: `unwrap`, `unwrap_err`, and `expect` prove as
  straight-line functions under `-DCANON_NO_REQUIRE` — result's panic
  surface is `require_msg`-only, so unlike option's `expect` no result
  function contains a handler call in the verified configuration; the
  2 inherited handler goals are definition-presence inheritance only
  (VERIFY-015).

WP discharges 185 of the 215 obligations automatically — 138 at Qed, 15
at Alt-Ergo, plus 13 Terminating and 19 Unreachable. As with error.h and
option, this is a small default-`Typed` run; the 30 residuals are
feature-gap goals, not goals the heavier provers would close (each
resolves at Qed in 2–6ms then buckets). The full per-goal breakdown is
in the `wp-proof-result` CI artifact.

### Residual goals (30)

All 30 are documented under VERIFY-015. They split into 2 inherited and
28 own.

**Inherited from contract.h (2):**
`typed_contract_default_handler_terminates`,
`typed_contract_default_handler_loop_invariant_established` — the
VERIFY-006 category 4 pair, re-emitted under the Typed prefix. Unlike
option (which reaches the handler through `expect`'s
`CANON_INVOKE_HANDLER_`), result's `require_msg`-only panic surface is
fully compiled out under `-DCANON_NO_REQUIRE`, so these 2 goals arise
purely from the handler's definition being present in the TU; no result
function calls it.

**result-own — combinator function-pointer dispatch (28):** the same
verifier feature gap as option's 32 (VERIFY-014) and region_end's
opaque-hook dispatch (VERIFY-011 category 1 / OWN-003): no `calls`
clause for an arbitrary callee, `\valid_function` unimplemented in
Frama-C 29. Cluster sizes are structural — `map`/`map_err` 6 each
(calling branch rewraps through the known constructor), `and_then`/
`or_else` 4 each (return the callee's Result directly), `eq` 8 (one
`assert_rte_function_pointer` goal per pointer across its two calling
branches). Full goal list, split-numbering notes, and per-combinator
manual-proof arguments: see VERIFY-015 in `docs/deviations.md`.

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** Not a verifier feature
> gap: the contracts' claims for every callback were false for some callbacks
> they admitted, as in option's section, and the handler's pair was false as
> written. See the note under the summary.

### MCDC-007 cross-reference

result's MC/DC audit is **clean**: 28/28 condition outcomes covered,
measured through `vmacros/coverage/result_cover.c` — no MCDC-006-style
ceiling exists because result's `require_msg`-only panic surface
vanishes under `-DCANON_NO_REQUIRE`, leaving no panic branch in the
measured set (the same fact that leaves result with no handler-call WP
goals: the two evidence streams agree on the surface's absence). Of the
28 outcomes, 22 are the generated `result_int_VErr_*` conditions —
attributed to `vmacros/vdrivers/result_verify.h`, the file containing
the `DEFINE_RESULT_FUNCTIONS` expansion site — and 6 are cover-driver
scaffolding in `result_cover.c`. See MCDC-007 for the attribution
finding and its forward implications for vec/deque/fold.

### Driver mechanism note

result follows option's driver template exactly (see the option
section's driver mechanism note and `docs/vmacros.md`), with two
module-specific choices worth recording: the representative
instantiation uses **distinct T and E types** (`int`, enum `VErr`) so
the tagged union is genuinely two-typed, and the driver verifies the
**default named-`val`-member layout** (`CANON_RESULT_ANON_UNION` is not
exercised — it changes field-access syntax, not logic, and keeping the
proof and coverage streams on one layout keeps them comparable). The
cover TU takes its instantiation from the driver include — the literal
one-instantiation-two-consumers form — which is why the generated
conditions attribute to the driver header (MCDC-007, finding 2).

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg` runtime checks away;
  ACSL `requires` clauses provide the static guarantees. For result
  this removes the *entire* panic surface — see the panic-surface note
  above.
- **`-DNDEBUG`**: standard release-mode flag.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I semantics \
    -I vmacros \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  vmacros/vdrivers/result_verify.h
```

Expected output: `Proved goals: 207 / 213` with 6 unproved goals, the pin
since VERIFY-039 G14: the run-time checks that a callback is a valid
function (`185 / 215` with 30 when enforced: the 2 contract.h handler
goals + 28 combinator function-pointer-dispatch goals), and 14+ expected
`[wp:union]` warnings (VERIFY-015's union-model hypothesis — not
failures).

---

## semantics/borrow.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — in place |
| **Baseline commit**    | 262a503 (Canon-C CI #1110); report-only first at 383bf9f (CI #1109); enforced as of #1111 |
| **Functions**          | 24 of 24 non-macro functions annotated and proved |
| **Proof obligations**  | 2439 / 2458 discharged automatically (99.23%)   |
| **Unproved**           | 19 (17 inherited + 2 own; all documented under VERIFY-016) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **CI enforcement**     | Yes — 2439/2458 with 19 named goals expected    |
| **MC/DC coverage**     | 94.7% (36/38 condition outcomes — see MCDC-008) |
| **CI artifact**        | `wp-proof-borrow` (full per-goal breakdown)     |

> **Correction (2026-10-20, VERIFY-039 G13, G14 and G17).** The table and the
> sections below give the figures and readings of enforcement. Since 767a151
> the job pins 2451 / 2465 with 14 unproved (first run CI #1368, held at
> CI #1373); G13 had moved it to 2439 / 2460 with 21 (7624d8c, CI #1367). The
> 14 are slice.h's eight memcmp danglingness goals and checked.h's two,
> inherited, and 4 own: `borrowed_bytes_eq`'s two at memcmp, and two at
> `borrowed_str_eq`'s call to `str_equal`. The own pair below was not a
> feature gap but false for calls the contract admitted: `\dangling` is a
> property of the bytes compared, and comparing the bytes of a pointer to a
> freed block met every precondition. Since 7624d8c `borrowed_bytes_eq`, and
> `str_equal`, require that no compared byte hold a dangling address, and
> `borrowed_str_eq` requires the same of its views: the four hold for every
> admitted call, wait on WP's `\dangling`, and are filed by name under
> VERIFY-008's Category 3, and VERIFY-016's own block is retired. Of the 17
> inherited below, the seven of slice.h's that G14 and G17 closed had not held
> for every admitted call (see slice.h's section).

borrow.h is the fourth semantics/ module verified and the second
semantics/ header verified **in place** (after error.h): its 24
non-macro functions are annotated in place, slice.h-style, while
`DEFINE_BORROWED_SLICE` remains outside the verified surface — parked
on the single-file macro-family list in `docs/vmacros.md`, per the
DEFINE_SLICE disposition. That pairing (in-place-verified non-macro
surface + parked macro family) is slice.h's structure (VERIFY-007);
borrow.h is the first semantics/ header to carry it. The single-file
families are a distinct category from the multi-file Shape-B driver
modules per `docs/vmacros.md` — the split here is in-place-verified
vs. parked, not Shape A vs. Shape B. It uses `Typed+Cast` — forced
transitively by slice.h's casts plus borrow.h's own `(const u8 *)`
cast in `borrowed_bytes_slice` — so, unlike error.h/option/result,
its CI wrapper retains the CVC5-presence check the `Typed+Cast`
headers carry.

> **Correction (2026-12-14, VERIFY-258).** The paragraph above is
> retained as written. Since VERIFY-025, `DEFINE_BORROWED_SLICE`'s
> contracts are in its macro body, as `DEFINE_SLICE`'s are, and
> `7 · Proofs: -CC` proves them at `i32` (family borrow), every goal but
> the fourteen borrow.h's own unit leaves: neither family is parked.

The verified configuration is the **default build** (`CANON_LIFETIME`
off, `-DCANON_NO_REQUIRE -DNDEBUG`): the `BORROW_LT_*` macros expand
to nothing, so WP sees the exact shipped bodies of the v1.2.x ABI
guarantee. The lifetime-debug path is runtime-only by construction
(OWN-001 §7), validated by `test/semantics/borrow_test.c` across all
16 CI configs.

### Function inventory

All 24 non-macro functions annotated and proved (residuals are
call-site/feature-gap goals, not function failures):

- **borrowed_ptr (6)**: `from`, `from_lifetime`, `null`, `get`,
  `is_valid`, `eq`
- **borrowed_str (9)**: `from`, `from_lifetime`, `from_cstr`, `empty`,
  `get`, `is_valid`, `len`, `eq`, `slice`
- **borrowed_bytes (9)**: `from`, `from_lifetime`, `from_cbytes`,
  `empty`, `get`, `len`, `is_valid`, `eq`, `slice`

The two `_from_lifetime` variants are contract-identical to their
`_from` counterparts in the verified configuration (the lifetime
parameters are consumed by no-op macros).

### What is proved

- **No specification vocabulary of its own**: every contract uses
  slice.h's exported predicates (`cbytes_invariant`, `str_invariant`,
  `str_valid`) directly — borrow.h defines zero ACSL predicates.
- **Defensive NULL semantics as behaviors**: the three `_get`
  functions (and `is_valid`/`len`) carry complete + disjoint
  `null_b`/`non_null` behavior splits matching the shipped
  release-mode contract ("NULL → safe empty") — the same branches the
  CANON_NO_REQUIRE-gated tests cover in the measurement stream.
- **Full functional spec where the body is self-contained**:
  `borrowed_bytes_slice` proves a complete two-behavior clamping spec
  (`returns_empty`/`returns_sub`, complete + disjoint), and
  `borrowed_bytes_eq` proves the **full content-equality
  postcondition** through memcmp's libc contract. *(2026-11-18,
  VERIFY-087: on the path through `memcmp` that proof is of nothing.
  memcmp's precondition on dangling bytes, which WP compiles as
  `n <= 0`, contradicts the length past the call; see "Past `memcmp`'s
  call". It holds on the paths before the call.)*
- **Partial spec by delegation where the callee's was partial**:
  `borrowed_str_eq` carries `str_equal`'s ensures trio of before
  VERIFY-396 (boolean result, length-mismatch ⇒ false, same-view ⇒
  true), and since VERIFY-400 the content too, which `str_equal` states
  since VERIFY-396: true exactly where the characters are the same.
- **Day-one initialization/validity clauses**: guarded `\valid_read`
  and `\initialized` preconditions in implication form (the
  VERIFY-012 lesson applied at authoring time) closed the memcmp
  `valid_s1/s2` and all initialization goals at
  `borrowed_bytes_eq`'s call site — only the two danglingness goals
  remain (the `\dangling` feature gap).
- **Dead-guard discharge as a named goal**: the assertion
  `dead_by_invariant: \false` inside `borrowed_bytes_eq`'s one-NULL
  guard **proved**, formally establishing the guard unreachable under
  `cbytes_invariant` — the cross-stream half of MCDC-008.
- **Source-tag inertness**: the `source` debug field appears in no
  validity clause; the header never dereferences it.

### Contract-alignment note (round 2)

The first landing (CI #1109) mirrored slice.h's callee contracts by
shape and carried 27 unproved — the final 19 plus 8 call-site
chaining goals (`cbytes_from`'s two requires clauses at both `_from`
constructors, `str_valid` requires at `str_slice`/`str_equal` call
sites, and an unprovable full-equality ensures on `borrowed_str_eq`).
Aligning the four affected contracts to slice.h's real clauses
(262a503, CI #1110) closed all 8 with zero executable change and
removed two duplicate borrow-local predicates. The 19-goal residual
set is the identical named subset of #1109's 27 — name-stable across
both runs by construction.

### Residual goals (19)

All 19 are documented under VERIFY-016. All are Timeouts (0 Unknown,
0 Failed). They split into 17 inherited and 2 own.

**Inherited (17)**: slice.h's full 15-goal surface (VERIFY-007/-012 —
12 memcmp valid/danglingness + 1 strlen valid_string + the 2
contract.h handler goals), re-emitted byte-identically, plus
checked.h's 2 (VERIFY-002), prefix-flipped `typed_` → `typed_cast_`
under this TU's model. The sixth composability confirmation, and the
smallest inherited surface since memory.h — borrow.h's TU pulls in
checked.h + slice.h only (no ptr.h, no memory.h).

**borrow-own (2)**:
`typed_cast_borrowed_bytes_eq_call_memcmp_requires_danglingness_s1/s2`
— the known memcmp `\dangling` feature-gap class (VERIFY-007/-008)
at the header's only direct libc call. **No new residual class**: the
first downstream header since error.h to add none (no combinators, no
hooks, no function-pointer dispatch).

### MCDC-008 cross-reference

borrow.h's gcov-measured MC/DC is 36/38 = 94.7%, its documented
ceiling. The three `_get(NULL)` defensive outcomes were closed at
CI #1106 by `CANON_NO_REQUIRE`-gated tests (reachable by design in
the coverage build); the two remaining outcomes are the one-NULL
guard this section's `dead_by_invariant` goal proves dead — the
seventh cross-stream closure and the first carried by a named
in-body assertion, giving the closure a regression detector in
**both** evidence streams (the coverage job's per-line debug step and
the WP wrapper's proved-set check). See MCDC-008.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg` runtime checks
  away; ACSL `requires` clauses provide the static guarantees. Unlike
  memory.h's panic surface, borrow.h's `_get` functions pair the
  assertion with a defensive branch that survives the flag — specced
  as the `null_b` behaviors, covered by the gated tests.
- **`-DNDEBUG`**: standard release-mode flag.
- **`CANON_LIFETIME` off (default)**: the verified configuration; see
  the summary note and OWN-001 §7.

### Reproduction

```bash
frama-c -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  semantics/borrow.h
```

Expected output: `Proved goals: 1609 / 1621` with the 12 documented
unproved goals, the pin since VERIFY-413 (`1608 / 1620` since VERIFY-400; `1486 / 1498` since VERIFY-399; `2471 / 2485` since VERIFY-396; `2451 / 2465` since VERIFY-039 G14 and G17;
`2439 / 2458` with
19 when enforced, VERIFY-016).


---

## semantics/diag.h

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — in place |
| **Baseline commit**    | bb269f9 (Canon-C CI #1134, actions run 28967245082); report-only first at d8566d5 (CI #1132, 300s), re-measured name-stable at 1597a51 (CI #1133, 120s); enforced as of 1965b23 (#1135) |
| **Functions**          | 13 of 13 non-macro functions annotated and proved |
| **Proof obligations**  | 3050 / 3060 discharged automatically (99.67%)   |
| **Unproved**           | 10 (2 inherited + 8 own; all documented under VERIFY-017) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-variadic-no-translation -wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **CI enforcement**     | Yes — 3050/3060 with 10 named goals expected    |
| **MC/DC coverage**     | 97.7% (86/88 condition outcomes since VERIFY-073; 84/86 before — see MCDC-009) |
| **CI artifact**        | `wp-proof-diag` (full per-goal breakdown)       |

> **Correction (2026-10-20, VERIFY-039 G14).** Since 767a151 the job pins
> 3050 / 3058 with 8 unproved, all diag.h's own (first run CI #1368, held at
> CI #1373). The inherited pair below, contract.h's handler goals, was false
> as written, not unprovable by construction: the invariant was `\false`, and
> the handler's contract stated no `terminates` clause, so WP 29 checked the
> default, that it terminates. Since c9ac146 the handler states
> `terminates \false;` and its loop carries no invariant: the invariant's two
> goals are gone and the termination is proved. diag.h inherits no residual
> now; its eight are VERIFY-017's block, unchanged.

> **Note (2026-12-29, VERIFY-385): this unit's goals changed.** `diag_push`
> on a full chain keeps the root cause and drops the frame after it, and states
> so, `push_root_kept`; its loop starts one frame later.
> Its push measured the goals and VERIFY-386 pins them: 3090 / 3090 at x86_64
> and 3094 / 3094 at Cortex-M4, none unproved; at MSP430X's small model
> 3091 / 3094, three parts of what a push says of the frames it keeps past the
> 120 s, argued in VERIFY-386.

> **Note (2026-11-13, VERIFY-073).** Since VERIFY-073's run 2 the job pins
> 3073 / 3074 with 1 unproved, diag_init's memset goal. diag_push's shift of
> a full chain was the memmove this section describes; it is now a loop that
> copies one frame at a time, with invariants WP proves, and
> `push_frames_preserved` and `push_shift_semantics` state the earlier
> frames kept whole, not only their `.code`. The seven goals the memmove
> left, its validity pair, the shift's three parts and the assigns pair, are
> gone or proved, and diag_test.c checks the whole frames at run time. What
> the contract does not state is that a frame's `file` and `func` are still
> strings after a push: WP proved it in none of four forms, nor a program
> that pushes twice and renders (VERIFY-073, runs 1 and 1b). gcov counts
> 86/88 condition outcomes now: the loop's condition, covered both ways,
> and MCDC-009's two open ones. Where this section speaks of the memmove,
> the `.code`-only shift, eight own residuals and 84/86, it describes the
> header before VERIFY-073.

> **Note (2026-11-18, VERIFY-087).** Since VERIFY-087's run 3 the job pins
> 3071 / 3071, every goal proved. diag_init's `memset` of `sizeof(d)`
> bytes asked WP's typed model, which counts a `Diag` in cells of its
> members' types, for more cells than a `Diag` has (at x86_64, 1288 bytes,
> 1057 cells): false there, its precondition was the goal left unproved,
> and taken as a hypothesis after the call, it made what WP proved past
> it, `init_empty` among it, of nothing (VERIFY-087 run 1, WP's smoke
> tests). `diag_init` is now an initializer, `Diag d = {0};`, which WP
> reads as the members' values; it proves `init_empty` of them. diag.h
> has no residual: where this section speaks of diag_init's memset goal,
> of a residual at the memset site or of 3073 / 3074, it describes the
> header before VERIFY-087.

> **Note (2026-12-03, VERIFY-173).** The job pins 3073 / 3073, every goal
> proved: `error_message`'s case for `ERR_EMPTY`, which this unit proves with
> `error.h`, a part of its postcondition and one of its frame.

diag.h is the fifth semantics/ module verified and the third verified
**in place** (after error.h and borrow.h) — completing the semantics/
layer. Its 13 `static inline` functions are annotated in place; the
four call-site expansion macros (`DIAG_PUSH`, `DIAG_PUSH_FMT`,
`DIAG_RETURN_IF`, `DIAG_PROPAGATE`) are outside the verified surface,
parked on the single-file macro-family list in `docs/vmacros.md` and
exercised by `test/semantics/diag_test.c`. It uses `Typed+Cast` —
uniquely, forced by diag.h's **own** byte-view casts (the `(char *)`
views of `Diag`/`DiagFrame` at the memset/memmove sites and in
`push_no_alias`'s `\separated` clause), making it the first
semantics/ header to originate the model requirement rather than
inherit it transitively — so its CI wrapper retains the CVC5-presence
check the `Typed+Cast` headers carry.

The verified configuration is the default shipped build
(`-DCANON_NO_REQUIRE -DNDEBUG`): `require_msg` in diag_push and
`DIAG_PUSH_FMT` compiles out, so contract.h contributes only the
definition-presence handler pair.

### Function inventory

All 13 non-macro functions annotated and proved (residuals are
call-site/feature-gap goals, not function failures):

- **Construction & reset (2)**: `diag_init`, `diag_clear`
- **Pushing (1)**: `diag_push`
- **Inspection (8)**: `diag_depth`, `diag_has_error`, `diag_frame_at`,
  `diag_root`, `diag_latest`, `diag_root_code`, `diag_latest_code`
  (+ the shared `frame_strings_ok`/`diag_invariant` predicate
  vocabulary they consume)
- **Output (3)**: `diag_print`, `diag_render_frame`, `diag_render`

### What is proved

- **Complete + disjoint behavior splits everywhere the API is
  NULL-safe**: `diag_clear` and `diag_push` carry
  `null_diag`/`valid_diag` splits; all three rendering functions carry
  three-way `no_buffer`/`null-or-empty`/`rendered` splits matching the
  documented "NULL-safe: returns 0 / no-op" contracts.
- **Full push semantics through a byte-level libc call**: on the
  overflow path, `push_depth_bounds`, `push_depth_step`, and
  `push_overflow_flag` all **prove through the memmove** — WP frames
  `d->depth` correctly past the `(char *)` write. `push_shift_semantics`
  deliberately pins only `.code` across the shift (full-frame fidelity
  is a documented weak spec in the `error_message` sense,
  runtime-verified by diag_test.c's overflow tests; the byte-level
  memmove spec cannot support field-level equalities — the residual
  class).
- **Message termination**: `push_msg_terminated` proves via the
  bounded scan loop's invariants (`copy_len_bounds`, `copy_scanned`)
  plus the explicit terminator write.
- **Buffer termination through trusted stdio axioms**: `rf_terminated`
  and `r_terminated` prove against the snprintf axiom's conditional
  `term` ensures; diag_render carries a `render_terminated` loop
  invariant that survives both the writing (`rem > 0`, fresh witness
  from the axiom) and measure-only (`rem == 0`, empty assigns range)
  iterations.
- **Dead-guard discharge as a named goal**: the assertion
  `dead_by_invariant_clamp: \false` inside diag_push's overflow clamp
  **proved** — under `diag_invariant`, both paths reaching the clamp
  give `depth < DIAG_MAX_FRAMES`, so the path is infeasible. Notable
  for what the proof traverses: on the overflow path the contradiction
  depends on the decrement surviving the memmove, so the proof
  demonstrates precisely where the byte-view gap ends (depth framing
  holds) even while frame-content goals at the same call site resist.
  The cross-stream half of MCDC-009 outcome 1.

### Trusted stdio axioms

diag.h carries two `__FRAMAC__`-gated redeclarations of `snprintf` and
`fprintf` — **assumed specifications** (extern, no body; WP axioms)
that exist because Frama-C 29's stock variadic handling emits an open
`assigns *(buf+(0..))` range the Typed+Cast model rejects ('Invalid
infinite range', aborting the run). They require
`-variadic-no-translation` so the specs bind to the untranslated
calls. Two clauses are deliberate judgment calls, recorded normatively
in VERIFY-017: `format != \null` instead of `valid_read_string`
(the validity goal is triple-prover-resistant even for literals — 32
caller obligations, all timeouts, at CI #1132/#1133 — and every call
site passes a literal), and an unconditional termination ensures whose
encoding-error side rests on the same hosted-libc environmental
assumption as MCDC-009's permanent outcome-2 measurement residual —
one assumption, cited by both evidence streams.

### Spec-alignment chronology (round 1 → pinning)

The report-only first run (d8566d5, CI #1132, 300s) returned 2968/3027
with 59 unproved. 49 of the 59 traced to the round-1 stdio specs, not
the code or the in-place contracts: 32 `valid_read_string(format)`
caller obligations plus 17 `rf_/r_terminated` casualties of the
ensures-free round-1 snprintf axiom. An intermediate run (1597a51,
CI #1133, 120s) re-measured the same header goal-for-goal identically
to the 300s run — the residual set is name-stable across both
timeouts, refuting time-starvation directly. The trusted-axiom
alignment closed all 49 with zero executable change (bb269f9,
CI #1134: 3050/3060, exactly 10 unproved), the toolchain byte-identical across
all three runs. The 10 are the identical named subset of the round-1
59 — name-stable across three runs by construction.

### Residual goals (10)

All 10 are documented under VERIFY-017. All Timeouts at the pinning
run; the diag_init memset goal oscillates Timeout/Unknown across runs
(the wrapper counts the classes together). They split 2 inherited +
8 own.

**Inherited (2)**: `typed_cast_contract_default_handler_terminates` /
`_loop_invariant_established` — VERIFY-006 cat 4, definition-presence
only under `CANON_NO_REQUIRE` (no diag function contains a handler
call), prefix `typed_cast_` per this TU's model (the VERIFY-016 flip).
The **smallest inherited surface of any residual-carrying header**:
diag.h's TU pulls in types.h, contract.h, and error.h only, and
error.h is VERIFY-013 clean. Seventh composability confirmation.

**diag-own (8)**: the libc byte-view class (VERIFY-007/-008 pattern at
two new sites) — diag_init's memset byte-view validity (1), diag_push's
memmove call-site validity pair (2), the `.code`-equality
`push_shift_semantics` parts (3), and the assigns-framing pair against
the byte-level write (2). **No new residual class**: round-1's
predicted stdio-intrinsic class did not materialize — with sound
axioms the stdio surface contributes zero residuals.

### MCDC-009 cross-reference

diag.h's gcov-measured MC/DC is 84/86 = 97.67%, its documented ceiling
(reached at CI #1120, when the render-pair gap closure grew the
denominator 46 → 86 and surfaced two pre-verification defects, both
fixed). The two open outcomes have **distinct dispositions** — a first:
the diag_push overflow clamp is invariant-dead and WP-closed via the
named `dead_by_invariant_clamp` assertion (the eighth cross-stream
closure, second named-assert, detectors in both streams), while
diag_render's `n < 0` encoding-error skip is **libc-environmental** —
permanently open by design, with no corresponding WP goal, sharing its
assumption with the snprintf axiom's `term` ensures. See MCDC-009.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg` runtime checks
  away; ACSL `requires` clauses provide the static guarantees.
- **`-DNDEBUG`**: standard release-mode flag.
- **`-variadic-no-translation`** (WP invocation, not a preprocessor
  define): required for the trusted stdio axioms to bind — see the
  axioms section above.

### Reproduction

```bash
frama-c \
  -variadic-no-translation \
  -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I semantics \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  semantics/diag.h
```

Expected output: `Proved goals: 3090 / 3090`, the pin since VERIFY-386,
thirteen goals more since `diag_push` keeps the root cause (VERIFY-385)
(`3077 / 3077` since VERIFY-196, four more since `diag_print` reads the depth
once; `3073 / 3073` since VERIFY-173; `3071 / 3071` since VERIFY-087's run 3; `3073 / 3074` with 1 documented
unproved goal from VERIFY-073; `3050 / 3058` with 8 from VERIFY-039 G14;
`3050 / 3060` with 10 when enforced, VERIFY-017).


---

## data/vec (driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — driver   |
| **Baseline commit**    | 96dd41d (Canon-C CI #1152, run 3); report-only chronology 1eeb58c (CI #1150, run 1) → 8a3bb1e (CI #1151, run 2); enforced as of e663e2c (CI #1154); ratcheted 1c54f0c (CI #1202, API-001) and 43a46b1 (CI #1247, F4 closure — measured at c427548 / CI #1246) |
| **Functions**          | 37 generated `vec_int_*` functions contracted and proved |
| **Proof obligations**  | 5285 / 5473 discharged automatically (96.56%) — 5271 / 5467 before VERIFY-023 |
| **Unproved**           | 196 (123 inherited + 73 subject-side: 53 own + 20 fresh result(Bool, Error) instantiation; VERIFY-018 incl. Correction note 2026-07-16 and DEMONSTRATED note 2026-08-17; 0 Failed) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **CI enforcement**     | Yes — pinned `5285 / 5473` (5271 / 5467 before VERIFY-023) + zero-Failed + exact count 188 + by-name roll-call (set equality); ratcheted at CI #1247 (43a46b1) |
| **MC/DC coverage**     | 98.1% (157/160 condition outcomes since VERIFY-062; 155/158 before — see MCDC-010) |
| **CI artifact**        | `wp-proof-vec` (full per-goal breakdown)        |

> **Correction (2026-10-20, VERIFY-039).** The table and the sections below
> give the figures of enforcement, brought up to date at VERIFY-023. Since
> a79b69d the job pins 5474 / 5569 with 95 unproved (first run CI #1369, held
> at CI #1373): memory.h's 31 and arena.h's 2, inherited; option's six and
> result's six at (`Bool`, `Error`), the run-time checks on the callbacks'
> pointers since G11; and 50 own, each filed by name (VERIFY-039's batch 1):
> 24 under the block on a loop without annotations in a macro body, 21 under
> VERIFY-017's byte-view block, 2 under VERIFY-008's Category 1, and one each
> under the blocks on byte ranges compared by pointer order, on a call framed
> by the callee's default `assigns`, and on a struct exchange whose operands
> may overlap. G11 closed the option arm's 26 termination, exit and frame
> goals and the result arm's 14, which did not hold for every callback the
> contracts admitted (a4f8f5f, b52bba6), and G18 made vec's alloc and free
> state the heap's state, so that their frames, proved from the allocators',
> rest on true ones (806bdeb). The job's pin comment gives each step.

> **Note (2026-10-20, VERIFY-040 round 1).** Since 62ce2a0, the round's
> ratchet, the job pins 5475 / 5569 with 94 unproved (first run CI #1374):
> `swap` requires its operands the same vec or separated (49d38d7), and its
> first postcondition, the struct exchange's, is proved, so the own residuals
> are 49 and the block on a struct exchange whose operands may overlap is
> retired.

> **Note (2026-10-21, VERIFY-040 round 2).** Since the score's ratchet the
> job pins 5481 / 5574 with 93 unproved, the line CI #1375 measured, two
> goals more than round 2 predicted, both proved. `extend` states its frame
> as postconditions and `append_array` its frame above the new elements
> (ec88871), so `extend`'s `ok` frame and its goal are gone and the block on
> a call framed by the callee's default `assigns` is retired; memory.h
> states `regions_overlap` by `\separated` (2d36ca1), and `append_array`'s
> no-overlap goal stays, the byte view, filed under VERIFY-017's block, so
> that the block on byte ranges compared by pointer order is retired too.
> The own residuals are 48.

vec is the **third driver-verified Shape-B module** (after option and
result) and the **first data/-layer module verified** — verification's
entry into data/. WP runs over `vmacros/vdrivers/vec_verify.h`, which
instantiates the real shipped macros at `int` via the
`DEFINE_VEC_STRUCTS` / `DEFINE_VEC_FUNCTIONS` split (landed upstream
as VERIFY-018 finding F3 before the driver was drafted — the
split-patch-first ordering is now the standing checklist item for
deque). It is the **first driver on the `Typed+Cast` model**: unlike
option/result's by-value structs, vec crosses `void*` boundaries —
`(int*)mem_alloc(bytes)`, and `int*` buffers through
`mem_copy`/`mem_move`'s `void*` parameters — so its CI wrapper carries
the CVC5-presence check of the Typed+Cast family. The TU is the
largest verified to date: the facade pulls slice.h, ptr.h, arena.h →
memory.h and the full substrate, plus the option and result
instantiations the driver composes (5467 goals at HEAD).

The verified configuration is the default shipped build
(`-DCANON_NO_REQUIRE -DNDEBUG`, `CANON_LIFETIME` off): vec's entire
panic surface (3 `require_msg`, 10 `ensure_msg`, zero direct handler
calls) compiles away, so the driver's `requires` clauses are
load-bearing and contract.h contributes only the definition-presence
handler pair.

### Function inventory

All 37 generated functions contracted and proved (residuals are
call-site/feature-gap/model goals, not function failures):

- **Constructors & teardown (5)**: `init`, `empty`, `alloc`,
  `arena_alloc`, `free`
- **Push family (3)**: `push`, `try_push`, `push_unchecked`
- **Element access (8)**: `get`, `get_option`, `get_unchecked`, `at`,
  `set`, `first`, `last`, `data`
- **Pop family (2)**: `pop`, `pop_option`
- **Queries (5)**: `len`, `capacity`, `remaining`, `is_empty`,
  `is_full`
- **Structural mutation (4)**: `clear`, `insert`, `remove`,
  `remove_option`
- **Bulk (3)**: `append_array`, `extend`, `fill`
- **Misc (2)**: `swap`; iterator pair `iter_init`, `iter_next`
- **Slices (2)**: `slice_init`, `slice_get`
- **Lifetime plumbing (2)**: `lifetime_open_`, `lifetime_close_`
  (no-ops under the verified `CANON_LIFETIME`-off configuration)

The three `DEFINE_VEC_SLICE` facade views
(`as_slice`/`as_slice_full`/`as_bytes`) are **measured** in the cover
TU (MCDC-010) but not yet WP-driven — the facade-widening pass is a
recorded follow-up. The optional `_range`/`_fmt` extension files are
deferred per `docs/vmacros.md`; the core decl/impl/defn surface is
what this entry verifies.

### What is proved

- **Complete + disjoint behavior splits across the NULL-safe API**:
  every fallible function carries explicit
  null/empty/full/out-of-range/ok behavior splits matching the
  documented "NULL → error/no-op" contracts, proved complete and
  disjoint.
- **Capacity discipline**: push/insert/append preserve
  `len <= capacity`; the too-big constructor legs
  (`capacity > CANON_VEC_MAX_CAPACITY / sizeof(int)`) prove degenerate
  results; `alloc`/`arena_alloc` prove **branch-complete** — the
  `!checked_mul` overflow branches are formally dead under the
  preceding capacity guard (the WP half of MCDC-010's U1/U2
  infeasibility rows).
- **Length/index semantics through the transfer calls**: insert/remove
  length steps, index bounds, and the untouched-prefix framing prove
  through `mem_move`'s byte-level contract; the element-content
  equalities across the transfer are the documented category-(d)
  residuals (frame-only memcopy/memmove specs — the VERIFY-017
  `push_shift_semantics` shape).
- **Composed option/result plumbing**: `get_option`, `pop_option`,
  `remove_option`, and the `result__Bool_Error` returns prove against
  the composed driver contracts (the run-1 → run-2 composition fix;
  see VERIFY-018's method lesson R1). The `[wp:union]` warnings on the
  `.val.err` postconditions are the expected VERIFY-015
  union-model standing hypothesis, re-cited here.

### Run chronology (report-only → enforced)

Run 1 (1eeb58c, CI #1150, 5h21m): 4988/5350, 362 unproved — spec-less
composed callees drowning provable goals (lesson R1). Run 2 (8a3bb1e,
CI #1151): 5208/5413, 205 — driver composition landed; inherited
surface stabilized at 143 names. Run 3, the baseline (96dd41d, CI
#1152): 5184/5380, 196 (193 Timeout + 3 Unknown + 0 Failed) —
delegate narrowing closed 9 own goals (62 → 53); the two
retry-variance candidates failed a third consecutive run and were
pinned. Enforcement went green on its first run (e663e2c, CI #1154)
with the set name-identical for the third consecutive run, while
prover attribution, source line numbers, and roll-call order all
shifted beneath it — the empirical validation of name-only,
order-independent matching.

### Residual goals (196)

All 196 are documented under VERIFY-018 (incl. Correction note
2026-07-16) — 121 inherited **byte-identically** (arena.h 46, option
combinators 32, memory.h 20, slice.h libc 13, ptr.h 6, checked.h 2,
contract.h handler pair 2; the core arm equal to arena.h's pinned list
verbatim — fragment indices and Timeout/Unknown sub-verdicts
reproduced — and the option arm equal modulo the typed_→typed_cast_
prefix; pinned name-stable across three runs), 22 on the **fresh
result(Bool, Error) instantiation** (a type pair not verified in
VERIFY-015's home unit: 20 goals matching the family's home profile
family/count/split-exactly, 8 home assigns goals never emitted under
the driver's lighter contracts, 2 new union get_* mem-access goals —
attribution open, VERIFY-018 F4), and 53 vec-own in four categories:
**(e)** 2 allocation-model plumbing goals (`\fresh`/`\freeable`
feature gap at alloc/free delegation), **(d)** 5 element-transfer
ensures (frame-only memcopy/memmove specs), **(g)** 24 fill
macro-body-loop goals (ACSL loop annotations cannot survive macro
definition — unprovable by construction; MC/DC is the primary
evidence, all three fill legs covered; deque's shift loops
pre-classified here), and **(h)** 22 Typed+Cast int↔char bridging
goals (assigns-framing and transfer call-requires at the typed/void*
boundary). Zero `rte_function_pointer` goals on vec functions — the
first module without the OWN-003 dispatch class of its own.

> **Correction (2026-10-20, VERIFY-039 batch 1).** Category (g) is not
> unprovable by construction: the loop carries no annotation, which under
> `-C`, the preprocessing `frama-c-vec` uses, could not attach, and under
> `-CC` could (VERIFY-025). Its 24 goals are true, filed by name under
> VERIFY-039's block on a loop without annotations in a macro body,
> specification-bound.

> **Note (2026-10-22, VERIFY-040 round 3).** Since a95276e the loop carries
> its invariants, frame and variant, written in `IMPL_VEC_FILL`. Under `-C`
> they are stripped, as above, and the 24 stay in `frama-c-vec`, under the
> same block; under `-CC` they attach, and `cc-vec` and `cc-vec_struct` prove
> fill's goals (CC #58).

### MCDC-010 cross-reference

vec's cover TU measures 155/158 = 98.10%, its documented ceiling from
the first run (CI #1146), byte-stable through enforcement. The three
open outcomes carry two dispositions: U1/U2 (the `!checked_mul` true
outcomes in alloc/arena_alloc) are **guard-redundancy-infeasible and
WP-corroborated** — this entry's branch-complete constructor proofs
are the proof-stream half — and U3 (heap `!buf`) is
**environmental**, with the arena sibling's covered exhaustion leg
demonstrating the exclusion is heap-specific. The Shape-B attribution
check confirmed vec as the third variant: generated conditions
attribute to `vec_cover.c` itself (direct `DEFINE_VEC`
instantiation), with `vec_impl.h`'s functions-but-no-conditions
fingerprint standing as the Shape-A-drift tripwire. See MCDC-010.

### Preprocessing flags

- **`-DCANON_NO_REQUIRE`**: compiles `require_msg`/`ensure_msg`
  runtime checks away; the driver's ACSL `requires` clauses provide
  the static guarantees.
- **`-DNDEBUG`**: standard release-mode flag.
- **`CANON_LIFETIME` off** (default): the lifetime plumbing pair are
  no-ops in the verified configuration (OWN-001 §7 precedent).

### Reproduction

```bash
frama-c \
  -wp -wp-rte \
  -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" \
    -I core/primitives \
    -I core \
    -I semantics \
    -I data \
    -I . \
    -DCANON_NO_REQUIRE \
    -DNDEBUG" \
  vmacros/vdrivers/vec_verify.h
```

Expected output: `Proved goals: 5042 / 5133` with the 91 documented unproved
goals, the pin since VERIFY-428 (`5018 / 5109` since VERIFY-413; `4903 / 4994` since VERIFY-407; `4695 / 4786` since VERIFY-400; `4574 / 4665` since VERIFY-399; `5559 / 5652` since VERIFY-396; `5521 / 5614` since VERIFY-390; `5517 / 5610` since VERIFY-376; `5505 / 5598` since VERIFY-173; `5503 / 5596` since VERIFY-062,
`5495 / 5588` since VERIFY-059, `5483 / 5576` since VERIFY-058;
`5475 / 5568` since the VERIFY-008 overlap
fix, CI #1380; `5481 / 5574`
since VERIFY-040 round 2's score, `5475 / 5569` with 94 since round 1,
`5474 / 5569` with 95 since VERIFY-039 G18, `5285 / 5473` with 188 at
VERIFY-023, 196 before it;
VERIFY-018), 0 Failed. Wall time ~3h05m (CI #1247;
~2h50m before the F4 contracts added their 38 goals)
(timeout-dominated; see VERIFY-018's runtime record).


---

## data/deque (driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals) — driver   |
| **Baseline commit**    | 5ae441d (Canon-C CI #1234, run 1) → 08bdf42 (CI #1237, run 2, set-identical); enforced as of db0a864 (CI #1238); re-confirmed 06e4cad (CI #1239) and dbf31c3 (CI #1240). Superseded pre-fix measurement: 0738eb5 (CI #1231) |
| **Functions**          | 24 generated `deque_int_*` functions contracted and proved |
| **Proof obligations**  | 1601 / 1668 discharged automatically (95.98%)   |
| **Unproved**           | 67 (2 inherited handler + 32 option arm + 28 fresh result(Bool, Error) + 5 deque-own; VERIFY-019; **0 Failed, 0 Invalid, 0 Stepout**) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed` |
| **CI enforcement**     | Yes — pinned `1601 / 1668` + zero Failed/Invalid/Stepout + exact count 67 + by-name roll-call over all 67 (set equality) |
| **MC/DC coverage**     | 100.00% (82/82 condition outcomes — see MCDC-011) |
| **CI artifact**        | `wp-proof-deque` (full per-goal breakdown)      |
| **Job runtime**        | ~52 min (vs vec's ~2h50m; deque is not the workflow's long pole) |

> **Correction (2026-10-20, VERIFY-039 batch 2, G11 and G14).** The table and
> the sections below give the figures and readings of enforcement. Since
> 767a151 the job pins 1656 / 1673 with 17 unproved (first run CI #1368, held
> at CI #1373): option's six and result's six at (`Bool`, `Error`), the
> run-time checks on the callbacks' pointers, and the 5 own, `swap`'s. G11
> closed the option arm's 26 and the result arm's 22 termination, exit and
> frame goals, which did not hold for every callback the contracts admitted
> (a4f8f5f, b52bba6), and G14 the handler's pair, false as written (c9ac146).
> The swap cluster is not vec's class widened: its five clauses about `*b` are
> true, and WP generates the fact that proves them, then drops it in its own
> hypothesis filter, because `*b` is stored from a local whose value came from
> its initializer and each clause names one field. `tmp`, whose address is
> never taken, is a value no store reaches, so the account of the obstacle as
> `tmp`'s preservation across the second struct write does not fit the model.
> The five are filed by name under VERIFY-039's block on a struct stored from
> an initialised local, stated field by field.

> **Note (2026-10-20, VERIFY-040 round 1).** Since 62ce2a0, the round's
> ratchet, the job pins 1653 / 1665 with 12 unproved (first run CI #1374):
> `swap` admits `a == b`, the call `test_swap_self` makes, and states each
> side of the exchange as one conjunction (d0dea31). Both are proved, deque
> has no own residual, and the five's block is retired.

> **Note (2026-12-03, VERIFY-173).** The job pins 1655 / 1667 with the same
> 12 unproved: `error_message`'s case for `ERR_EMPTY`, a part of its
> postcondition and one of its frame, both proved. `pop_front` and
> `pop_back` on an empty deque return `ERR_EMPTY`, where they returned
> `ERR_INVALID_STATE`, and their contracts say so, with no goal added.

deque is the **fourth driver-verified Shape-B module** (after option,
result and vec) and the **second data/-layer module**. WP runs over
`vmacros/vdrivers/deque_verify.h`, which instantiates the real shipped
macros at `int` via the `DEFINE_DEQUE_STRUCTS` /
`DEFINE_DEQUE_FUNCTIONS` split — VERIFY-018 finding F3's standing
checklist item, executed at CI #1225 with the expansion verified
byte-identical to the pre-split monolithic macro across four
linkage/type combinations *before* the driver was drafted.

### Model: Typed, not Typed+Cast

Unlike vec — the first driver on `Typed+Cast`, which crosses `void*`
boundaries through `mem_alloc` and `mem_copy`/`mem_move` — deque's own
implementation contains **zero casts**, and its include closure is
types/limits/contract/ownership + error + option + result. None of the
cast-originating headers (memory.h, ptr.h, slice.h, arena.h,
checked.h) appear. deque is therefore the first data/-layer driver on
plain **Typed**. The flag is load-bearing and the job banner says so:
it is what made the VERIFY-018 F4 control possible.

### The load-bearing fact: `size <= capacity`

deque is a **ring**, not a shifting buffer. Every index update is
modular — `(tail + 1) % capacity`, `(head + 1) % capacity`, and the
two `(x == 0) ? capacity - 1 : x - 1` decrements. Two obligations
follow, and **both are discharged by the invariant rather than by any
runtime guard**:

1. **Division by zero.** `% d->capacity` is UB at capacity == 0, and
   no body tests capacity directly. push_*'s `size >= capacity` and
   pop_*'s `size == 0` early returns make the modulus unreachable at
   capacity == 0 *only* under `size <= capacity`, which at capacity 0
   forces size 0 and trips both guards.
2. **Unsigned wrap.** `deque_int_remaining`'s `capacity - size` is
   computed unguarded on the non-NULL leg — the module's canary, and
   the structural analogue of vec's `fill()`.

Both proved on every run. The driver carries the ring relation
`tail == (head + size) % capacity` as a **separate** predicate from
the validity view, so that a functional-correctness failure could
never be mistaken for a failure to prove absence of RTE. (The relation
is guarded by `capacity > 0`, since at capacity 0 it would itself
divide by zero.)

### Residual goals (67)

| Arm | Goals | Nature |
|-----|-------|--------|
| contract.h handler pair | 2 | Inherited, definition-presence only — deque has zero direct `CANON_INVOKE_HANDLER_` calls |
| `typed_option_int_*` | 32 | Inheritance: `option_verify.h`'s verified instance at `int`, re-included. Zero `typed_cast_` prefixed — same model as option's home unit, so no prefix transform applies |
| `typed_result_Bool_Error_*` | 28 | Fresh instantiation, full home contract set attached (20 family profile + 8 `assigns`) |
| `typed_deque_int_swap_ensures_6..10` | 5 | deque-own: the swap cluster, an inherited class widened beyond Typed+Cast |
| **core substrate** | **0** | deque's closure contains none of the headers vec inherited its 91 core goals from |

> **Note (2026-10-20, VERIFY-040 round 1).** The table is the set at
> enforcement, 67. The handler pair closed at VERIFY-039 G14, the option arm's
> 26 and the result arm's 22 at G11, and the swap cluster's five since d0dea31
> (CI #1374), each side of the exchange stated as one conjunction: the job
> pins 12, the option arm's six and the result arm's six.

### Zero core-substrate inheritance

vec inherited 91 core goals byte-identically from arena.h's roll-call.
deque inherits none. Every prior composability confirmation showed
residuals propagating *downward* without amplification; deque
establishes the complementary half — **a module does not inherit what
it does not include** — and is the first module in the arc whose
inherited surface is smaller than its predecessor's. Predicted before
the first run and confirmed on all five enforced runs.

### Memory-model invariance

The driver proves identically under `Typed` and `Typed+Cast`: same
1601/1668, same Qed/solver/terminating/unreachable partition, same 67
residual names modulo the `typed_` → `typed_cast_` prefix, across
seven runs (five Typed, two Typed+Cast controls with the positive
control established). Recorded as **VERIFY-019-M**; it is the
model-axis analogue of arena-32's width-axis result.

### Stability

Five enforced-configuration runs report one distinct decomposition:
proved 1601/1668, Qed 1239, solver-discharged 277, terminating 38,
unreachable 47, residual 67. Solver *attribution* moved across that
span (Alt-Ergo 228–244, CVC5 16–30, Z3 17–24) and the
Timeout/Unknown split oscillated on `swap_ensures_10`, while the
67-name set did not move. **Which goals need a solver at all is
invariant; which solver reaches them first is scheduling** — the
clearest justification available for the house rule that pools Timeout
with Unknown.

### MCDC-011 cross-reference

`vmacros/coverage/deque_cover.c` measures **82/82 (100.00%)** with
zero justification rows and confirms Shape B by attribution
(`deque_impl.h`: functions and lines, "No conditions", under both
TUs). See MCDC-011.

### Preprocessing flags

`-DCANON_NO_REQUIRE -DNDEBUG`, `CANON_LIFETIME` off (OWN-001 §7).
Under this configuration `init`'s four guards, both `*_unchecked`
triples, `swap`'s pair **and `peek_front`/`peek_back`'s d/out guards**
all compile away, so the driver's `requires` clauses are load-bearing.
deque has no `ensure_msg` sites at all. The peek/pop NULL-guard
asymmetry this exposes is VERIFY-019 F1.

### Reproduction

```
frama-c -wp -wp-rte \
  -wp-model Typed \
  -wp-prover alt-ergo,z3,cvc5 \
  -wp-timeout 120 \
  -wp-split \
  -cpp-extra-args=" -I core/primitives -I core -I semantics -I data -I . \
                    -DCANON_NO_REQUIRE -DNDEBUG" \
  vmacros/vdrivers/deque_verify.h
```

The `Typed+Cast` control is the same command with the model changed;
it is wired as `.github/workflows/f4-control.yml`
(`workflow_dispatch` only, gates nothing).

## data/bitset.h (in-place contracts, interposition driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals)            |
| **Baseline commit**    | 95526a9 (Canon-C CI #1259, surface complete) → enforced 6cb78da (CI #1260) at 158 → ratcheted 4241a10 (CI #1265) to 163 after the F2/F5 fixes → re-confirmed 16d0f0b (CI #1266). Report-only chronology: #1249 (221), #1256 (218), #1257 (172), #1258 (163 own-66), #1259 (158) |
| **Functions**          | 32 contracted and proved, all in place in `data/bitset.h` |
| **Proof obligations**  | 4845 / 5008 discharged automatically (96.75%) — 4839 / 5002 before VERIFY-023 |
| **Unproved**           | 163 (2 handler + 32 option_usize inheritance + 58 core substrate + 71 bitset-own; VERIFY-020; **0 Failed, 0 Invalid, 0 Stepout**) |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **CI enforcement**     | Yes — pinned `4845 / 5008` + zero Failed/Invalid/Stepout + exact count 163 + by-name roll-call over all 163 (set equality, both directions). **Gate wired at CI #1285**: until then the step computed the verdict but could not fail the build (VERIFY-020 reading note). |
| **MC/DC coverage**     | 100% (144/144 condition outcomes since VERIFY-403; 138/138 with VERIFY-402; 97.1%, 134/138, before — see MCDC-012) |
| **CI artifact**        | `wp-proof-bitset` (full per-goal breakdown)     |
| **Job runtime**        | ~2h50m                                          |

> **Correction (2026-10-20, VERIFY-039).** The table and the sections below
> give the figures of enforcement. Since a79b69d the job pins 4963 / 5041 with
> 78 unproved (first run CI #1369, held at CI #1373): memory.h's 31, bits.h's
> 12, borrow.h's 4, and option's six at `usize`, the run-time checks on the
> callbacks' pointers since G11 (ec6a30b), inherited; and 25 own. Of the 71
> own below, 30 closed with VERIFY-039's G4 entry 3, G6, the bounds of two
> loops by `word_count`, and G8, which found `bitset_not`'s loop invariant and
> postcondition false as written, the postcondition proved from the invariant,
> and 16 at G10 (ec56091): the null guards read `bs->words` where sixteen
> contracts did not require `*bs` readable. The 25 are filed by name: 15 under
> VERIFY-017's byte-view block, 2 under the block on a call framed by the
> callee's default `assigns`, and 8 under three blocks of VERIFY-039's batch
> 3, on the word count through a wrap at the capacity bound, on bit-level
> identities on the padding word, and on two clauses `bitset_find_next`'s code
> establishes and its specification omits. The job's pin comment gives each
> step.

> **Note (2026-12-29, VERIFY-385): this unit's goals changed.** `bitset_or`
> ends with `bitset_clear_padding`, as `bitset_xor` does, and ensures
> `bitset_pad`: a larger set's bits past its capacity had stayed.
> Its push measured the goals and VERIFY-386 pins them: 5021 / 5095 with the
> same 74 unproved.

> **Note (2026-10-20, VERIFY-040 round 1).** Since 62ce2a0, the round's
> ratchet, the job pins 4967 / 5043 with 76 unproved (first run CI #1374):
> `bitset_init` asserts its word count's step below the capacity bound and at
> it (e4e2635), two goals added and proved, and its `ensures_3` and
> `ensures_5` are proved, so the own residuals are 23 and the block on the
> word count through a wrap is retired.

> **Note (2026-10-21, VERIFY-040 round 2).** Since 73a7b86, the round's
> ratchet, the job pins 4978 / 5052 with 74 unproved (first run CI #1375):
> `bitset_assign` returns before its calls when `bs` or its words are null
> (ebe7b05), nine goals added and proved, and its `null` frame's two parts
> are proved, so the own residuals are 21 and the block on a call framed by
> the callee's default `assigns`, under which the two were filed, is
> retired. The new decision's four condition outcomes are covered: MC/DC,
> which the table gives as at enforcement, is 134/138 at CI #1375 (MCDC-012).

> **Note (2026-10-25, VERIFY-008, the overlap fix; held at CI #1380; added
> 2026-11-03).** Since 6fb8442 the job pins 4972 / 5046 with the same 74
> unproved: `mem_regions_overlap` compares the two addresses as
> `uintptr_t` values, and its goals in this unit go from 37 to 31, all
> proved. This section kept the earlier pin until the docs sweep of
> 2026-11-03.

> **Note (2026-11-04, VERIFY-058).** Since its run 3 the job pins
> 4974 / 5048 with the same 74 unproved: ptr.h's two `in_object` calls,
> both proved.

> **Note (2026-11-05, VERIFY-059).** Since its run 3 the job pins
> 4986 / 5060 with the same 74 unproved: the results of ptr.h's two bounds
> checks, twelve goals, all proved.

> **Note (2026-12-29).** Since VERIFY-376 the job pins 4998 / 5072 with the
> same 74 unproved: what memory.h's contracts say of the bytes that `mem_copy`
> and `mem_swap` write, 12 goals, all proved.

> **Note (2026-12-31, VERIFY-422).** `bitset_and`, `bitset_or` and `bitset_xor`
> say which bits they leave, from what both bitsets held before the call, and
> `bitset_clear_padding` that every bit below the capacity stays. The job pins
> 4290 / 4363 with 73 unproved, one of the bitset's own more: that a mask of ones
> has each of its bits set, which WP does not know. CBMC checks it, on sets of up
> to 192 bits.

bitset is the **fifth driver-verified module** and the **third
data/-layer module**, and it is the first that is not Shape B.

### Not a Shape-B driver: interposition

`data/bitset.h` is a plain non-macro header. Its 32 functions carry
their ACSL **in place**, like `borrow.h` and `diag.h`, and its
conditions attribute to `data/bitset.h` itself in the MC/DC table — so
it has no cover TU and needs none.

`vmacros/vdrivers/bitset_verify.h` exists for one reason:
`bitset.h` self-instantiates `option_usize` (finding F3) so frama-c can
be handed the header directly, but that instantiation is
**uncontracted**, and `bitset_find_*_option` call into it. The driver
`#include`s a *contracted* `option_usize` first so those call sites have
specifications to discharge against. It contracts none of bitset's
functions. The 32-goal option arm is therefore **inheritance**, as in
deque — not a fresh instantiation as in vec. See `docs/vmacros.md`.

### Model: Typed+Cast

Forced by `bitset_as_bytes` / `_as_cbytes` / `_as_borrowed_bytes`,
which hand `bs->words` (a `u64*`) to byte-view constructors. Goal names
carry the `typed_cast_` prefix throughout. An earlier draft of this arc
predicted plain Typed; corrected before the first run.

### The 71 own residuals

Derived by the job rather than hardcoded, and summing exactly:

| n | class |
|---:|---|
| 26 | array framing on and / or / xor / not — writing `words[w]` leaves `words[0..w-1]` alone, which WP does not frame for free |
| 22 | Group 1 single-bit family + init |
| 9 | clear_all / set_all frames over symbolic mem_zero / mem_set ranges |
| 6 | P4 Typed+Cast bridge at the three as_bytes sites |
| 8 | queries and finds |
| **71** | smallest own-residual set of any driver-verified module (vec 196, pool 119, region 114, arena 91, deque 67) |

> **Correction (2026-10-20, VERIFY-039).** The comparison in the last row is
> not one: 71 is bitset's own set, and the figures beside it are other units'
> totals of unproved goals, three of them units verified in place, not through
> a driver. Among the driver-verified modules at this baseline every other own
> set was smaller, option's 32, result's 28, vec's 53 and deque's 5: bitset's
> 71 was the largest. At CI #1373 bitset's own set is 25, against vec's 50,
> deque's 5, option's and result's 6 and range.h's 0.

> **Note (2026-10-20, VERIFY-040 round 1).** At CI #1374 bitset's own set is
> 23, vec's 49 and deque's 0.

> **Note (2026-10-21, VERIFY-040 round 2).** At CI #1375 bitset's own set is
> 21 and vec's 48.

The job prints an `UNCLASSIFIED` line naming any stray if the class list
ever stops partitioning — added after the first derived version summed
to 77 (prefix collision: `bitset_set_` also matches `bitset_set_all_`)
and the second to 68 (`test_*` and `xor_call_*` matched no class). Both
errors were invisible to reading and obvious to arithmetic.

### The specification-strength cap (F4)

`bits_popcount`, `bits_ctz` and `bits_clz` are specified at RANGE
strength only — `0 <= \result <= 64` — by a written decision in bits.h.
`bitset_count` therefore cannot claim `\result <= bs->capacity` (only
`<= 64 * word_count`); `bitset_is_full` delegates and is capped
transitively; `find_*` cannot claim minimality, and the `_option`
wrappers inherit the cap a second time.

The cap is exactly one word wide. `\result == BITSET_NPOS || \result <
capacity` IS proved, straight from the explicit guard. This is a new
residual shape for the campaign — see `docs/decision-families.md`
Shape 5 — because every prior ceiling was prover weakness, and this one
is upstream specification weakness.

### DO NOT SIMPLIFY: `bitset_pad`

```
capacity % 64 == 0 || (words[wc-1] >> (capacity % 64)) == 0
```

The disjunct is redundant for the LOGIC and load-bearing for the
PROVER. `% 64` bounds the shift exponent syntactically in [0,63];
replacing it with `bitset_rem(bs)` requires the solver to derive the
bound from `bitset_sized` first, and until it does the term is
`x / 2^k` with k free — memory blow-up, which `-wp-timeout` cannot
bound because a timeout bounds time, not resident memory. Experiment
E1 tried exactly this and took the CI runner down twice (CI #1254).

The same lesson recurred on a **precondition** at F5: deleting
`requires bs == \null || bs->words != \null`, verified redundant
beforehand, cost five `assert_rte_mem_access` goals. Full account in
VERIFY-020.

> **Correction (2026-10-20, VERIFY-039 batch 3 and G10).** E1's lesson holds;
> F5 is not a second instance. At `bitset_not`, F5's control, the same commit
> (61e1312) widened the first precondition to admit `bs->words == \null` as
> well as deleting the clause, and after the widening the clause was no longer
> redundant: it had excluded a non-null `bs` that points to no readable
> `Bitset` and whose `words` reads null, the state in which each function's
> null guard reads `bs->words` undefined. The five goals were that read's
> checks, false in a state the contracts then admitted, not timeouts of a
> correct specification. G10 (ec56091) requires `*bs` readable, and they
> closed at CI #1358.

### Reproduction

```
frama-c -c11 -cpp-extra-args="-I. -DCANON_NO_REQUIRE -DCANON_BITS_FORCE_FALLBACK \
                             -DCANON_CHECKED_FORCE_FALLBACK" \
  vmacros/vdrivers/bitset_verify.h \
  -wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast \
  -wp-prover alt-ergo,z3,cvc5
```

See `docs/deviations.md` (VERIFY-020) for the full residual
classification and the five findings F1–F5, and MCDC-012 for the
coverage-stream record.

---

## data/priority_queue.h (in-place contracts, for any comparator)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified, which element is in front included, since VERIFY-427; 1 own residual, by name |
| **Baseline commit**    | bfd1202 (Canon-C CI #1289, run 7, first measurement at the final contract state) → enforced 63d6705 (CI #1290), name-identical |
| **Functions**          | 24 contracted and proved in place, including `pq_cmp_`; `DEFINE_PRIORITY_QUEUE`'s 17 typed functions are proved at `int` by the `-CC` family `pq` since VERIFY-369 (this row said 41 in place until VERIFY-381, the 17 counted with them) |
| **Proof obligations**  | 4210 / 4246 discharged automatically (99.15%) since VERIFY-428, 4219 / 4255 (99.15%) since VERIFY-427, 4021 / 4057 (99.11%) since VERIFY-413, 4513 / 4584 (98.45%) at enforcement; the notes below have steps between |
| **Unproved**           | 36: 29 of memory.h's, result's six at (`Bool`, `Error`) and 1 own, the comparator's `\valid_function`; 71 at enforcement (43 + 22 + 6); **0 Failed, 0 Invalid, 0 Stepout** |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **Driver**             | `vmacros/vdrivers/priority_queue_verify.h`, since VERIFY-427: what the comparator is, and the lemmas (`priority_queue_lemmas.h`, and five files that `algo/`'s proofs share) |
| **CI enforcement**     | Yes: pinned `4210 / 4246` + zero Failed/Invalid/Stepout + exact count 36 + by-name roll-call (set equality); the 29 memory.h names are read from the memory job's own list at run time |
| **MC/DC coverage**     | 98.72% (77/78 condition outcomes since VERIFY-428, 1 justified — see MCDC-014) |
| **CI artifact**        | `wp-proof-priority-queue`                       |
| **Job runtime**        | ~2h45m                                          |

> **Correction (2026-10-20, VERIFY-039).** The table and the paragraphs below
> give the figures and readings of enforcement. Since de5a8d1 the job pins
> 4647 / 4688 with 41 unproved (first run CI #1370, held at CI #1373):
> memory.h's 31, inherited; result's six at (`Bool`, `Error`), a fresh
> instantiation (VERIFY-022); and 4 own. G12 (77cc69c) gave the queue's result
> instantiation `get_ok`'s and `get_err`'s contracts, removing the pair
> VERIFY-018's F4 called removable; G11 (b52bba6) closed the result arm's 14
> termination, exit and frame goals, which did not hold for every callback the
> contracts admitted, leaving the arm its six run-time checks; and G21
> (da2fce6) closed two of the six own, as below. The job's pin comment gives
> each step.

> **Note (2026-10-21, VERIFY-040 round 2).** Since 73a7b86, the round's
> ratchet, the job pins 4651 / 4689 with 38 unproved (first run CI #1375):
> memory.h states `regions_overlap` by `\separated` (2d36ca1), and the three
> copies between a caller's memory and the buffer are proved,
> `pq_push_result`'s with an assertion of its slot's step (2ca5475), one goal
> added and proved. The queue's own residual is the comparator's goal, and
> the block on byte ranges compared by pointer order across objects is
> retired.

> **Note (2026-10-25, VERIFY-008, the overlap fix; held at CI #1380; added
> 2026-11-03).** Since 6fb8442 the job pins 4645 / 4683 with the same 38
> unproved: `mem_regions_overlap` compares the two addresses as
> `uintptr_t` values, and its goals in this unit go from 37 to 31, all
> proved. This section kept the earlier pin until the docs sweep of
> 2026-11-03.

> **Note (2026-11-04, VERIFY-058).** Since its run 3 the job pins
> 4668 / 4706 with the same 38 unproved: ptr.h's two `in_object` calls and
> the queue's fifteen, 21 goals as WP splits them, all proved.

> **Note (2026-11-05, VERIFY-059).** Since its run 3 the job pins
> 4680 / 4718 with the same 38 unproved: the results of ptr.h's two bounds
> checks, twelve goals, all proved.

> **Note (2026-12-03, VERIFY-173).** The job pins 4682 / 4720 with the same
> 38 unproved: `error_message`'s case for `ERR_EMPTY`, two goals, both proved.

> **Note (2026-12-25, VERIFY-362).** The job pins 4722 / 4760 with the same
> 38 unproved: the exact results of compare.h's comparators at integer
> types, 40 goals, all proved.

> **Note (2026-12-25, VERIFY-365).** The job pins 4742 / 4780 with the same
> 38 unproved: the same of the four at `f32` and `f64`, 20 goals, all proved.

> **Note (2026-12-29).** Since VERIFY-376 the job pins 4754 / 4792 with the
> same 38 unproved: what memory.h's contracts say of the bytes that `mem_copy`
> and `mem_swap` write, 12 goals, all proved.

priority_queue.h is the **first in-place (Shape A) data/-layer module**. Its
central operation calls a **caller-supplied function pointer** from inside
its loops — region.h and the option/result combinators call function
pointers too, but as their last act; here the rest of the function depends on
what the call might have changed. That call was, until commit 5, an
information horizon: WP has no contract for an unknown callee, so everything
after `pq->cmp(...)` began with the queue's fields unknown, and ~99 of the
run-4 residuals were downstream of it.

> **Correction (2026-10-20, VERIFY-039 G19).** region.h does not call its
> hooks as its last act: `region_end` calls them in a loop, clears each slot
> after its call, and after the loop resets the arena and closes the region,
> all in state a hook can change. G19 found its goals after the call false for
> some admitted hooks, and its repair requires each hook to keep
> `region_hook_rule`, a predicate with no definition whose meaning is its
> comment, as no clause can state it of code behind a pointer.

**The comparator is any that writes nothing** (VERIFY-427). `pq_cmp_` is the
single call point. Its `calls` clause names compare.h's `algo_any_cmp`, which has
a contract and no body, and so stands for each comparator that keeps the
contract: it reads the two elements and its context, writes nothing, and answers
by their bytes, so that the same question has the same answer. The elements may
have any size. From VERIFY-022 until then the clause named compare.h's 24
comparators, and one of a caller's own was outside the proof. One that writes, or
answers by something else, still is.

**What is claimed** of every call:

- **the structure** (`pq_wf`): validity, positive `elem_size` and `capacity`, no
  product wrap, child indices that cannot wrap (F-WRAP), `len <= capacity`, a
  buffer valid and disjoint from the struct;
- **the order** (`pq_heap`): no element comes before the one above it, which for
  element `j` is element `(j - 1) / 2`. It is claimed of a comparator that is an
  order (`pq_orders`), as compare.h asks of each, and as its own 24 are proved to
  be (VERIFY-084);
- **the elements**: each value is there as many times as before, but for the one
  that comes or goes; and this whatever the comparator answers.

| call | what it says |
|------|--------------|
| `pq_init` | an empty queue, which is a heap |
| `pq_heapify` | a heap, of the elements that the buffer held |
| `pq_push_result` | after `Ok` the element that was given is there once more, and it is a heap still |
| `pq_pop_raw` | the front; that element is gone, every other is there, and it is a heap still |
| `pq_remove_at_result` | after `Ok` the element at that index is gone, every other is there, and it is a heap still |
| `pq_peek_raw` | the front |

`pq_push`, `pq_pop`, `pq_remove_at` and the typed functions pass the order on.
That no element comes before the front follows by an induction, which the provers
do not find: a loop proves it, in `7`'s family `pq_facts`. And three programs go
by the contracts alone, in `pq_callers`: two pops come in order; what a pop gives
does not come after what was pushed before it; the front of a queue made of any
elements comes after none of them.

CBMC checks the same by another method, for any comparator that is an order, on
queues of up to 7 elements (VERIFY-416), and for the typed functions at `int` on up
to 4 (VERIFY-369); and the tests pop what they pushed and ask that it ascends.

**The six own residuals at enforcement**: one `\valid_function(pq->cmp)`, unimplemented in
Frama-C 29; five `!regions_overlap` obligations at four `mem_copy` sites and
one `mem_swap` site, which memory.h states by pointer ordering and which
`\separated` therefore cannot discharge across bases — a memory.h
contract-shape finding and the **VERIFY-024 candidate**.

> **Correction (2026-10-20, VERIFY-039 batch 2 and G21).** Two of the five are
> not memory.h's pointer order. `pq_swap_`'s call to `mem_swap` and
> `pq_remove_at_result`'s call to `mem_copy` compare two slots of one buffer,
> where WP's order is defined and compares offsets; what the provers did not
> find was the step `a·x + x <= b·x` for slots `a < b` and the element size
> `x`. Since da2fce6 the queue states it as assertions before the two calls,
> proved, and both goals are proved (CI #1370). The four own left are the
> comparator's `\valid_function` check, under VERIFY-039's block on a call
> through a pointer to one of the listed comparators, and three copies between
> a caller's memory and the buffer, under its block on byte ranges compared by
> pointer order across objects.

The arc took eight commits and refuted three consecutive count predictions
before switching to named residual classes; the full history, the F-WRAP
finding, and the method notes are in VERIFY-022. The coverage arc that
preceded it, and the PQ-A finding that made six heap helpers internal, are
MCDC-014.

## data/range.h (in-place contracts, interposition driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals)            |
| **Baseline commit**    | c3c4e64 (Canon-C CI #1315, run 3, first measurement at the final code state) → name-identical fa05034 (#1316) → enforced 9f7a9d0 (CI #1317), name-identical |
| **Functions**          | 15 contracted and proved in place; `RANGE_FOR` (call-site macro) parked per `docs/vmacros.md` |
| **Proof obligations**  | 2611 / 2647 discharged automatically (98.64%)   |
| **Unproved**           | 36 — all inherited (32 option_isize + 2 contract handler + 2 checked.h), **0 own**; VERIFY-030; **0 Failed, 0 Invalid, 0 Stepout** |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed` |
| **CI enforcement**     | Yes — pinned `2611 / 2647` + zero Failed/Invalid + exact count 36 + by-name roll-call (set equality) |
| **MC/DC coverage**     | 100% (62/62 condition outcomes since VERIFY-402; 98.39%, 61/62, before — see MCDC-015) |
| **CI artifact**        | `wp-proof-range`                                |
| **Job runtime**        | ~30 min                                          |

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** Since 767a151 the job
> pins 2644 / 2652 with 8 unproved, all inherited (first run CI #1368, held at
> CI #1373): option's six at `isize`, the run-time checks on the callbacks'
> pointers, and checked.h's two. G11 (ec6a30b) gave `range_verify.h`'s copy of
> option's combinators the repaired contracts, closing 26 termination, exit
> and frame goals that did not hold for every callback the contracts admitted
> (2644 / 2654 with 10), and G14 (c9ac146) the handler's pair, false as
> written. range.h still has no own residual.

range.h is **module 18** and the **first module verified after the
argument-base saturation claim was written down** — the first prospective
test of it. VERIFY-028 pre-registered the predictions (bd1da17) before any
contract existed; VERIFY-029 scored runs 1–2 and pre-registered run 3
(9c1cdfc) before any run-3 code existed; VERIFY-030 closed it.

**What is claimed.** `range_wf` is exactly the header's two documented
invariants (`step != 0`, `step != ISIZE_MIN`). `range_count` gives the exact
number of values still to be yielded over mathematical integers, and every
function is proved against it over the **whole** `isize` domain: `range_len`
returns it exactly; `range_next` decrements it by one; `range_skip(n)` leaves
`max(0, count − n)`, landing on `current + n·step` when inside the range and
on `end` otherwise. **Not claimed**: the value sequence as a whole (no ghost
model of iteration), and anything about `RANGE_FOR`.

**Defects found before the prover ran** (VERIFY-028, by reading and probing):
F1, `range_len` undefined for spans wider than `ISIZE_MAX` (observed returning
0); F2a/F2b, `range_skip` reversing direction for `n > ISIZE_MAX` and
exhausting wide ranges early; F3, an unguarded `CANON_OPTION(isize)`; F4, a
caller precondition stated with `ensure_msg`. Tracing F1's consumers found
**F5**, a buffer overflow in `vec_extend_from_range` (`data/vec/vec_range.h`)
reachable through the public API. The existing suite passed on all of it.

**The arc.** Run 1, on the unfixed bodies, failed on exactly the goals the
defects falsify and on no others. Run 2 fixed them and falsified VERIFY-028
P6: 11 own residuals, from two causes — a MISRA-motivated wraparound form of
the F1 fix that was correct but opaque to the provers, and the nonlinear
bound `n·|step| ≤ span − 1`. Run 3 — declared in advance as the last
provability rewrite — removed the wraparound and added two lemmas
(`range_mul_le`, `range_div_shift`) that WP proves as goals of their own.
Own residuals: 12 → 11 → 0. **Zero new argument blocks** (P1 held), but not
unaided; VERIFY-029/030 say so and Table 5 carries the footnote.

## data/stringbuf.h (in-place contracts, no driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals)            |
| **Baseline commit**    | b785d52 (Canon-C CI #1322, first run at the final code state) → name-identical 50045d2 (#1324) → enforced by the commit carrying VERIFY-035 |
| **Functions**          | 29 contracted and proved in place (`stringbuf_printf` is a name alias) |
| **Proof obligations**  | 4226 / 4261 discharged automatically (99.18%) since VERIFY-428, 4202 / 4237 (99.17%) since VERIFY-413, 4082 / 4117 (99.15%) since VERIFY-407, 4029 / 4064 (99.14%) since VERIFY-400, 3907 / 3942 (99.11%) since VERIFY-399, 4892 / 4929 (99.25%) since VERIFY-396, 4825 / 4862 (99.24%) since VERIFY-390, 4821 / 4858 (99.24%) since VERIFY-376, 4809 / 4846 (99.24%) since VERIFY-059; 4767 / 4848 (98.33%) at VERIFY-035 |
| **Unproved**           | 35 — all inherited (arena.h's 31 + borrow.h's 4), **0 own**, since VERIFY-399; 37 since VERIFY-039's G18 (the notes below); 81 at VERIFY-035 (arena.h's 79 + borrow.h's 2 memcmp-danglingness); **0 Failed, 0 Invalid, 0 Stepout** |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast` |
| **CI enforcement**     | Yes — pinned `4226 / 4261` + zero Failed/Invalid/Stepout + exact count 35 + by-name roll-call (set equality); `4767 / 4848` and 81 at VERIFY-035 |
| **Trusted axiom**      | `vsnprintf` (`__FRAMAC__`-only): `term`, ISO C's guarantee only, true on glibc and musl; `sep`, the `restrict` pair for the format's first byte. The project's third. |
| **MC/DC coverage**     | 98.55% (136/138 condition outcomes, 2 justified — see MCDC-016) |
| **CI artifact**        | `wp-proof-stringbuf`                            |
| **Job runtime**        | ~35 min (35m 23s at `6 · Proofs: data/` #147, 2026-12-02); ~70 min at VERIFY-035 |

> **Note (2026-12-02, VERIFY-172).** Until today this table gave
> VERIFY-035's pins, and the notes below each step since; it now gives the
> job's, and the notes stay as the history.

> **Note (2026-10-20, VERIFY-039).** Since a79b69d the job pins 4795 / 4832
> with 37 unproved, all inherited (first run CI #1369, held at CI #1373):
> arena.h's 33 and borrow.h's 4, `borrowed_bytes_eq`'s two memcmp danglingness
> goals and the two at `borrowed_str_eq`'s call to `str_equal` that G13 added
> (7624d8c), true for every admitted call since that repair. The movements
> since VERIFY-035 are the substrate's, each step in the job's pin comment;
> stringbuf.h still has no own residual.

> **Note (2026-10-25, VERIFY-008, the overlap fix; held at CI #1380; added
> 2026-11-03).** Since 6fb8442 the job pins 4789 / 4826 with the same 37
> unproved: `mem_regions_overlap` compares the two addresses as
> `uintptr_t` values, and its goals in this unit go from 37 to 31, all
> proved. This section kept the earlier pin until the docs sweep of
> 2026-11-03.

> **Note (2026-11-04, VERIFY-058).** Since its run 3 the job pins
> 4797 / 4834 with the same 37 unproved: ptr.h's two `in_object` calls and
> arena.h's six, all proved.

> **Note (2026-11-05, VERIFY-059).** Since its run 3 the job pins
> 4809 / 4846 with the same 37 unproved: the results of ptr.h's two bounds
> checks, twelve goals, all proved.

stringbuf.h is **module 19** and the **second prospective test of the
argument-base saturation claim**. VERIFY-031 pre-registered the predictions
(9268da3) before any contract existed. VERIFY-032 scored them after run 2,
VERIFY-033/034 closed the last three goals with a callee fix, and VERIFY-035
enforced.

**What is claimed.** `stringbuf_wf` has five clauses: `data != NULL`,
`len < capacity`, `data[0 .. capacity-1]` writable, the struct is not inside
its own buffer, and `data[len] == '\0'`. The zero state (a `StringBuf z =
{0}`) is a behaviour of every NULL-safe function. Every append claims:

- `failure_unchanged`: on failure the string `data[0 .. len]` is unchanged;
- on success, `wf`, an unchanged prefix, and the exact length for byte
  appends;
- on success, which characters were added, by every append but the two that
  format: the source's as they were before the call, a source in the buffer
  itself among them; and by `append_n`, that it stops early only at a
  terminator (VERIFY-396; `append_char` said it before).

**Not claimed**:

- the characters of a formatted append, which `vsnprintf` chooses;
- `strlen(data) == len` (embedded NULs are legal);
- arena provenance;
- that a formatted append succeeds;
- the `%s`-argument half of the `restrict` precondition.

**Defects found before the prover ran** (VERIFY-031, by probe):

- **G1:** a documented-valid stale view, appended back, reached `memcpy`
  with overlapping regions. That is a contract abort in ordinary builds and
  undefined behaviour in the verified configuration.
- **G2:** `vsnprintf` was given the whole remaining capacity, so on musl
  every formatted append fails once more than 2 GiB is free.
- **G3:** the write pass's failure path overwrote the terminator.
- **G5:** an unstated `restrict` precondition.

Writing the contracts found **G6**: the helper's own `@pre` was violated by
its own caller. The suite passed on all of it under ASan and UBSan.

**The arc.** Own residuals ran 22 → 5 → 3 → 0:

- **Run 1**, on the unfixed bodies, reported every prover-visible defect at
  the seam the record named.
- **Run 2** fixed them.
- **Run 3** worked around WP's call-site frame rule with an early return
  and gave `append_n` a range invariant.
- **VERIFY-033** gave `arena_alloc` the frame clauses the header already
  stated for its three reset functions. That closed `init_arena`'s three
  goals and moved seven pins by +20, every new goal proved.

**Zero new argument blocks** (P1 held). G2, a defect only a second libc
reveals, stayed invisible to WP as pre-registered (P6): the axiom is true on
musl because musl's −1 satisfies it vacuously, and the contract cannot
promise success.

## data/vec/vec_range.h (in-place contracts under -CC, one clause in a driver)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals)            |
| **Baseline commit**    | 4d62cd8 (Canon-C CI #1384) → name-identical a78d00e (#1385) → enforced at 101b4a2 (#1386) |
| **Functions**          | 1 (`vec_int_extend_from_range`, from `IMPL_VEC_EXTEND_FROM_RANGE`), contracted in the macro body |
| **Proof obligations**  | 4600 / 4643 discharged automatically (99.07%) since VERIFY-428, 4576 / 4619 (99.07%) since VERIFY-413, 4465 / 4508 (99.05%) since VERIFY-407, 4375 / 4418 (99.03%) since VERIFY-400, 4254 / 4297 (99.00%) since VERIFY-399, 5239 / 5284 (99.15%) since VERIFY-396, 5201 / 5246 (99.14%) since VERIFY-390, 5197 / 5242 (99.14%) since VERIFY-376, 5185 / 5230 (99.14%) since VERIFY-173; 5183 / 5228 since VERIFY-079; 5179 / 5224 since VERIFY-059; 5167 / 5212 since VERIFY-058, 5159 / 5204 before |
| **Unproved**           | 43 — all inherited or fresh (arena.h's 31, range.h's 6, and result at (Bool, Error)'s 6), **0 own**; VERIFY-041, VERIFY-399 (45 before it); **0 Failed, 0 Invalid, 0 Stepout** |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast`, preprocessed with `-CC` |
| **CI enforcement**     | Yes — pinned `4600 / 4643` (VERIFY-428) + zero Failed/Invalid + exact count 43 + by-name roll-call (set equality) |
| **MC/DC coverage**     | 90.5% (38/42, measured from `vmacros/coverage/vec_range_cover.c`), 4 justified, each dead at a type — see MCDC-017 |
| **CI artifact**        | `wp-proof-vec-range`                            |
| **Job runtime**        | ~40 min                                          |

vec_range.h is **module 20** and the **third prospective test of the
argument-base saturation claim**. VERIFY-041 pre-registered it (de4afae)
before any contract. It is the first main-CI unit preprocessed with `-CC`,
chosen before any run so that the annotation of its loop, which lies in a
macro body, reaches the prover (VERIFY-040 block 1's cause). The unit does not
instantiate vec's functions, which the extension does not call: its closure
is arena.h's, result at (Bool, Error), range.h with option at isize, and vec's
structs at int.

**What is claimed.** Four behaviours, complete and disjoint: `invalid` (a
NULL vector or buffer, or step `ISIZE_MIN`), `overflow`, `too_big` and `room`.
Under `room`, success means the length grew by the range's count, the k-th new
element is `r.current + k * r.step`, and the elements below the old length
are unchanged. Failure means `ERR_OUT_OF_RANGE` with the length unchanged. At
`int`, a clause on the driver's prototype (`fits_ok`) claims success whenever
there is room and every value fits.

**Not claimed:** when a call with room succeeds at any type but `int`;
floating element types; the slots past `len` after a failure; anything under
`CANON_LIFETIME_DEBUG`.

**Defects found before the prover ran** (VERIFY-041, by probe):

- **F1:** a value the element type cannot hold was converted silently and
  the call returned Ok. The documentation put representability on the caller,
  in a note. Fixed by a check that returns `ERR_OUT_OF_RANGE`. The contract
  could not state the obligation itself, since ACSL in a macro body cannot
  name the macro's type parameter.
- **F2:** a range with step `ISIZE_MIN`, built by hand or through
  `range_make` under `CANON_NO_REQUIRE`, reached undefined behaviour in
  `range_len`. Fixed by returning `ERR_INVALID_ARG` before the call. Step 0
  keeps its result (Ok, nothing appended).

Run 1 verified the contract on the unfixed code. F2 showed at `range_len`'s
call precondition only, and F1 at the content invariant's preservation only,
as predicted. Run 2, on the fixed code, left no own residual.

## data/vec/vec_fmt.h (in-place contracts under -CC)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (with documented residuals)            |
| **Baseline commit**    | cf28c02 (Canon-C CI #1388) → name-identical re-run of the job (workflow run 40592358164) → enforced at 270494a (#1389) |
| **Functions**          | 2 (`vec_int_to_stringbuf`, `vec_int_to_stringbuf_cb`), contracted in the macro bodies |
| **Proof obligations**  | 4678 / 4723 discharged automatically (99.05%) since VERIFY-428, 4654 / 4699 (99.04%) since VERIFY-413, 4534 / 4579 (99.02%) since VERIFY-407, 4481 / 4526 (99.01%) since VERIFY-400, 4359 / 4404 (98.98%) since VERIFY-399, 5344 / 5391 (99.13%) since VERIFY-396, 5277 / 5324 (99.12%) since VERIFY-390, 5273 / 5320 (99.12%) since VERIFY-376, 5261 / 5308 (99.11%) since VERIFY-173; 5259 / 5306 since VERIFY-059; 5247 / 5294 since VERIFY-058, 5239 / 5286 before |
| **Unproved**           | 45 — 41 inherited or fresh (stringbuf.h's 35 and result at (Bool, Error)'s 6), **4 own**, all of `to_stringbuf_cb`, under VERIFY-042's two blocks; **0 Failed, 0 Invalid, 0 Stepout** |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast`, preprocessed with `-CC` |
| **CI enforcement**     | Yes — pinned `4678 / 4723` (VERIFY-428) + zero Failed/Invalid + exact count 45 + by-name roll-call (set equality) |
| **MC/DC coverage**     | 100% (26/26, measured from `vmacros/coverage/vec_fmt_cover.c`) — see MCDC-018 |
| **CI artifact**        | `wp-proof-vec-fmt`                              |
| **Job runtime**        | ~45 min                                          |

vec_fmt.h is **module 21** and the **fourth prospective unit** after the
saturation claim. VERIFY-042 pre-registered it (723d646) before any contract,
after two independent reviews, and it is the first such unit predicted to
need blocks: two, for the callback form's call through a pointer no clause
can list. Both were needed, as predicted, and no other.

**The API changed** (decided with the author before the contract): both
functions return `bool`, stop at the first element that does not fit, keeping
what was written, and the callback returns `bool`.

**What is claimed.** The format form keeps the StringBuf well-formed, never
shrinks it and leaves the prefix unchanged; it returns `false` for NULL
arguments or a StringBuf without a buffer, and `true` for an empty vector.
The callback form claims what every callback gives (VERIFY-039 G11): `false`
with no call, `true` for an empty vector, the callback's validity where it is
called, and termination and exit only off the calling branch.

**Not claimed:** the bytes formatted; which elements were written when the
result is `false` (the tests' evidence); anything a callback does; the `%s`
half of the format's separation; anything under `CANON_LIFETIME_DEBUG`.

**Defects found before the prover ran** (VERIFY-042, by probe):

- **F1:** when the StringBuf filled up, an element was skipped and later
  ones appended after the gap, silently. Now the function stops and returns
  `false`.
- **F2:** an unstated precondition, inherited from `stringbuf_append_fmt`:
  the format must not lie in the StringBuf's unused tail. It is now stated
  over the whole string, since a terminator in the tail is overwritten
  across iterations.
- **F3:** a callback that grew the vector ran the loop to capacity. The
  length and buffer are now read once, at entry.

**The four own residuals**, each argued in VERIFY-042: the run-time check
`\valid_function(cb)`, which WP 29 does not implement; and the callback loop's
invariant, variant and `items[i]` access, whose locals WP loses across a call
through an unlisted pointer, as at `region_end`.

## data/stack.h (in-place contracts under -CC)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (all residuals inherited)              |
| **Baseline commit**    | 497a011 (run 1, Frama-C stack #1) → f5cc32d (run 2, #2, the pins) → enforced from run 3 |
| **Functions**          | 14 (`stack_int_*`), contracted in the macro body |
| **Proof obligations**  | 5292 / 5359 discharged automatically (98.75%) since VERIFY-428, 5268 / 5335 (98.74%) since VERIFY-413, 5153 / 5220 (98.72%) since VERIFY-407, 4934 / 5001 (98.66%) since VERIFY-400, 4813 / 4880 (98.63%) since VERIFY-399, 5798 / 5867 (98.82%) since VERIFY-396, 5760 / 5829 (98.82%) since VERIFY-390, 5756 / 5825 (98.82%) since VERIFY-376, 5744 / 5813 (98.81%) since VERIFY-173, 5742 / 5811 since VERIFY-062, 5734 / 5803 since VERIFY-059, 5722 / 5791 since VERIFY-058, 5714 / 5783 before; the stack's own all proved (190 before VERIFY-062, not recounted since) |
| **Unproved**           | 67, **all inherited**: cc-vec's 67 names exactly (`vmacros/vdrivers/cc_pins/vec.txt`); **0 own**; 0 Failed, 0 Invalid |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast`, preprocessed with `-CC` |
| **Driver**             | `vmacros/vdrivers/stack_verify.h`: cc-vec's driver verbatim, plus `DEFINE_STACK(static inline, int)` |
| **CI enforcement**     | Yes, in `.github/workflows/proofs-data.yml` (job `frama-c-stack`): pinned `5292 / 5359` (VERIFY-428) + empty own set + the 67 inherited names (set equality) |
| **MC/DC coverage**     | 5/6, one outcome dead (`peek`'s `!last` true), measured from `vmacros/coverage/stack_cover.c` — see MCDC-019 in VERIFY-049 |
| **CI artifact**        | `wp-proof-stack`                                |
| **Job runtime**        | ~1 h                                            |

stack.h is **module 22**. Each function states the contract of the vec
function it calls. `push`, `try_push` and `pop` state their frame at the
top only, because WP frames a call by its callee's top-level `assigns`
(VERIFY-049 run 1: the per-behaviour frames left seven own goals). What those
seven said, that a refused call leaves the stack as it was, the four say since
VERIFY-407 as a result, `unchanged`, proved from what the vector's functions
say ("What a call that is refused leaves", above). `peek` and `peek_option`
have contracts of their own.

**Defects found before the prover ran** (VERIFY-049):
- **S1:** `DECLARE_VEC` and `DECLARE_DEQUE` did not compile, so the
  separate-compilation path of vec, deque, stack and queue had never been
  built. It is now tested by `separate_compilation_test`.
- **S2:** that path's four examples were wrong.
- **S3:** the quick start's comment was wrong.
- **S4:** `init`'s preconditions contradicted each other, and its refusal
  above vec's cap was undocumented.
- **S5:** `peek` wrote the stack when `out` pointed into its buffer.

**Not claimed:** anything at another element type, or under
`CANON_LIFETIME_DEBUG`.

---

## data/array.h (in-place contracts under -CC)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified (6 own residuals, each filed under an existing block) |
| **Baseline commit**    | 23bad5e (run 1) → 0ae029f (run 2, the same line and names) → enforced from run 3; VERIFY-087: 778a730 (its run 2, report-only) → enforced from its run 3 |
| **Functions**          | 20 (`array_int_8_*`), contracted in the macro body; loop annotations in `fill`, `fill_all` and `from_ptr` |
| **Proof obligations**  | 2018 / 2038 discharged automatically (99.02%) since VERIFY-421, 2012 / 2032 (99.02%) since VERIFY-400, 1891 / 1911 (98.95%) since VERIFY-399, 2876 / 2898 (99.24%) since VERIFY-396, 2856 / 2878 (99.24%) before |
| **Unproved**           | 20: **14 inherited** (cc-slice's 8 memcmp-danglingness names; from cc-vec's, option's 6) and **6 own**: both sets as VERIFY-052 predicted them by name, at both its runs, less the two `memset` preconditions VERIFY-087 removed with the calls and checked.h's two, proved since VERIFY-399; 0 Failed, 0 Invalid |
| **Own residuals**      | 4 byte views of the elements (`as_bytes`, `as_cbytes`, `memcmp`'s `valid_s1`/`valid_s2` in `equal`): WP's Typed+Cast does not carry an `int` range's validity to its bytes, bitset's P4 class; 2 `memcmp` danglingness goals in `equal`, which WP does not implement (VERIFY-008 Category 3, as VERIFY-039 G13 restated it). Filed by name (VERIFY-052, enforcement). |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast`, preprocessed with `-CC` |
| **Driver**             | `vmacros/vdrivers/array_verify.h`: option and `DEFINE_SLICE` at `int`, then `DEFINE_ARRAY(int, 8)` |
| **CI enforcement**     | Yes, in `.github/workflows/proofs-data.yml` (job `frama-c-array`): pinned `2018 / 2038` + the 20 unproved names (`PIN_NAMES`, set equality) |
| **MC/DC coverage**     | 43/46, three outcomes dead (`checked_mul`'s failure at `size_bytes`, `as_bytes`, `as_cbytes`), measured from `vmacros/coverage/array_cover.c` — see MCDC-020 in VERIFY-052; 42/46 until VERIFY-087, `from_ptr`'s `checked_mul` the fourth |
| **CI artifact**        | `wp-proof-array`                                |

array.h is **module 23**, the fixed-size companion of vec, with code of its own. Its
contracts name the element count as `sizeof(x.items) / sizeof(x.items[0])`,
since ACSL in a macro body cannot name the parameter `N`. `len` and
`size_bytes` state only `assigns \nothing`: their value is `N`.

**Defects found before the prover ran** (VERIFY-052):
- **A1:** `copy_from(&a, &a)` was `memcpy` on one object, undefined
  behaviour. It is now a struct assignment, defined for that case.
- **A2:** the documentation said `CANON_OPTION` and `DEFINE_SLICE` were
  needed only to use some functions; `DEFINE_ARRAY` always needs both.

**Proved of nothing until VERIFY-087:** `zero` and `from_ptr` called
`memset` on a local array, and `from_ptr` `memcpy`. WP's typed model
counts the array in `int` cells, not in bytes; the calls' preconditions
were false there, and past them WP proved the postconditions of nothing
(VERIFY-087 run 1). `zero` now returns `fill` of a zero of the element
type, and `from_ptr` starts from the same and copies element by element,
in a loop with its invariants; their contracts are as before.

**Not claimed:** anything at another element type or size; `equal`'s
result beyond the byte comparison it states (for element types with
padding, bytes may differ where values do not); and that comparison
itself, which WP proves past `memcmp`'s call, so of nothing ("Past
`memcmp`'s call", above).

---

## data/hashmap/ (in-place contracts under -CC)

### Summary

| Property               | Value                                          |
|------------------------|-------------------------------------------------|
| **Status**             | Verified, which element a call finds included, since VERIFY-414; 1 own residual, filed by name. A defect found after VERIFY-055's enforcement was repaired by VERIFY-056 (the note below) |
| **Baseline commit**    | VERIFY-055: 173b7a2 (run 1) → 978e4de (run 2) → enforced from run 3. VERIFY-056: 8152928 (run 1) → 2bad3cd (run 2, the same line and names) → enforced from run 3 |
| **Functions**          | 24, at `u64 → int`: 13 public (`buffer_size`, `init`, `clear`, `len`, `capacity`, `is_empty`, `load_factor`, `insert`, `get`, `get_or_null`, `contains_key`, `remove`, `iter_next`), nine helpers (`hm_home`, `hm_wrap`, `hm_normalize_hash`, `empty_slots_`, and since VERIFY-414 `find_`, `put_`, `take_`, `set_` and `empty_`) and the two lifetime no-ops; loop annotations in every loop |
| **Proof obligations**  | 3495 / 3535 discharged automatically (98.87%) since VERIFY-421, 3509 / 3548 (98.90%) since VERIFY-414, 3917 / 3957 (98.99%) since VERIFY-400, 3796 / 3836 (98.96%) since VERIFY-399, 4781 / 4823 (99.13%) since VERIFY-396, 4761 / 4803 (99.13%) since VERIFY-356 (`insert` updates a key at the load limit); 4735 / 4777 at VERIFY-187 (each probe loop's frame counted at the entry, and the four frame goals it left proved); 4731 / 4777 (99.04%) after VERIFY-175's change (`insert`'s `is_new_key` removed, and the nine parts its dead branch split off), pinned by VERIFY-176; 4740 / 4786 at VERIFY-173; 4738 / 4784 at VERIFY-056; 4585 / 4640 at VERIFY-055 |
| **Unproved**           | 40: **39 inherited** (bits.h's 13, one of `bits_extract` among them since VERIFY-421, which bits.h's own unit proves; slice.h's 8 memcmp-danglingness, result's 6 at `(Bool, Error)`, and option's 6 and result's 6 at `hashmap_val_t`) and **1 own**; 0 Failed, 0 Invalid, 0 Stepout |
| **Own residuals**      | 1 mask (`hm_home`: `x & (capacity - 1u) < capacity`), filed under VERIFY-039's fixed-width block and checked by CBMC (`tools/cbmc/hashmap.c`). `hm_wrap`'s, the other, is a comparison since VERIFY-414, and proved. The 4 frame goals of `insert` and `remove`, filed under VERIFY-056's block on the frames of the probe loops, are proved since VERIFY-187: each loop's frame counted at the entry. The probe distance bound, VERIFY-055's block of 13, retired at VERIFY-056 |
| **Prover setup**       | Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1        |
| **Frama-C version**    | 29.0 (Copper)                                   |
| **WP flags**           | `-wp -wp-rte -wp-split -wp-timeout 120 -wp-model Typed+Cast`, preprocessed with `-CC` |
| **Driver**             | `vmacros/vdrivers/hashmap_verify.h`: `hashmap.h` at `u64 → int`, with any hash function: WP knows no more of it than that it writes nothing and that equal keys have equal hashes. The lemmas are in `hashmap_lemmas.h`; what they take as axioms `7`'s family `hashmap_facts` proves, by loops |
| **CI enforcement**     | Yes, in `.github/workflows/proofs-data.yml` (job `frama-c-hashmap`): pinned `3495 / 3535` (VERIFY-421) + the 40 unproved names (`PIN_NAMES`, set equality); fails on any Failed, Invalid or Stepout goal |
| **MC/DC coverage**     | `hashmap_impl.h` 75/76 (98.7%) since VERIFY-414, whose code asks each question once, measured in place from the tests (94/96 at VERIFY-356, 90/92 at VERIFY-175, 91/94 at MCDC-021, 72/94 before it, 65/92 before VERIFY-056's fix and tests); the one missed outcome is dead (MCDC-021), as WP proves, and the coverage job's per-line step prints it. `hashmap_range.h` 16/16 and `hashmap_fmt.h` 18/18 (17/18 before MCDC-021), outside the unit |
| **CI artifact**        | `wp-proof-hashmap`                              |

> **Correction (2026-11-03): a defect in `remove`.** Found by an independent
> review of the residuals' argument, and reproduced through the API. On a
> map with every slot occupied, which the load cap allows at capacities 1
> and 2 only, `remove`'s backward shift runs out of steps and leaves its
> last slot occupied. At capacity 1, a removed key is still found, and a
> second remove of it wraps `len` from 0 to `SIZE_MAX`. No access leaves the
> slots; the answers are wrong. Six of the 13 goals filed under the probe
> distance bound, `remove`'s `ensures`, are false for a call the contracts
> admit. The other seven are true, but not for the argument's reason:
> `insert`'s loop lacks the invariant `psl <= i`. The pins do not move:
> they count what WP proves. VERIFY-055 is reopened; VERIFY-056 is the
> repair. **Repaired (VERIFY-056, enforced 2026-11-03):** `remove` empties
> the slot its shift ends at and decrements `len` only above 0, and
> `insert`'s loop states `psl <= i`. The six goals that were false and
> `insert`'s three are proved; four frame goals stay, filed under a block
> of their own. A test covers capacities 1 and 2, and the fuzz target draws
> them.

hashmap is **module 24**. Its contracts state an invariant per map,
`HASHMAP_FN(inv_)`, which `init` establishes and every call keeps:

- **its shape** (VERIFY-055): a capacity from 1 to 2^30, `capacity` valid slots
  apart from the map struct, and `len` the number of the slots that are used, at
  most three quarters of them, or all of one or two;
- **its order** (VERIFY-414), of each slot that is used: it holds its key's hash,
  and lies `psl` places after the slot that the hash names, its home (`placed_`);
  if it is not at home, the slot before it is used too, by an element as far from
  its own home, less one at the most (`led_`); and no other slot holds the same
  key (`once_`).

From the order follows what a map is for, and the contracts say it:

| call | what it says |
|------|--------------|
| `insert` | after `Ok` the map has the new value for the key, and for each other key what it had; `Ok(true)` if it had no such key; an error if it had none and is at its limit, and then nothing has changed |
| `get`, `get_or_null`, `contains_key` | the value that the map has for the key; none if and only if it has no such key |
| `remove` | the value that the map had; the key is gone, and each other key keeps its value |
| `init`, `clear` | no key at all |
| `iter_next` | the next slot that is used, and none is passed over |

A program states it with `HASHMAP_FN(maps_)(map, key, value)`, that the map has
this value for the key, and `HASHMAP_FN(lacks_)(map, key)`, that it has none. Six
that use a map are proved from this alone in `7`'s family `hashmap_callers`. Also
claimed: memory safety (`-wp-rte`), frames (`insert`, `remove` and `clear` write
only `len` and the slots; the queries nothing), the documented errors, and
termination.

**For keys of your own**: `HASHMAP_KEY_HASH(k)` and `HASHMAP_KEY_SAME(a, b)`,
defined before the header is included, name the logic functions that the hash and
the equality compute, for WP and Eva alone. Two keys that are the same must have
one hash, as `hashmap.h` asks of the C functions.

**Defects found before the prover ran** (VERIFY-054):
- `hashmap_init` accepted a buffer misaligned for its slots. It now
  refuses one with `ERR_INVALID_ARG`. At 32-bit MSVC, whose stack keeps 4
  bytes, a slot's 8 counts as 4 (VERIFY-180); the proofs read the other
  branch, which every other compiler takes.
- Two maps in one file, the separate-compilation recipe and
  `hashmap_range.h` were documented and never compiled. Each is now built
  by a test.

**One change for the proof** (VERIFY-055): `init` and `clear` empty the
slots with a typed loop, not `memset`, which WP's typed model does not carry
to the slots' fields.

**What WP needed of the code** (VERIFY-414). The search for a key was written four
times, in `get`, `get_or_null`, `insert` and `remove`; it is one function now,
`find_`, and Robin Hood's way in and the way out are two more, `put_` and `take_`.
Each has its contract, and the public functions put them together. What a program
gets is the same.

**Not claimed:** capacities above 2^30; `load_factor`'s value; anything at another
key or value type. Nor anything about `hashmap_range.h` (`collect_keys`,
`collect_values`, `HASHMAP_FOR_EACH`) or `hashmap_fmt.h` (`to_stringbuf`): the
driver includes `hashmap.h` alone.

**Checked by CBMC on small maps** (VERIFY-412, `tools/cbmc/hashmap_typed.c`, `18`):
the sixteen functions of the three headers, those two among them, and
`load_factor`'s value. A map there has 1, 2 or 4 slots and is any that is sound:
any keys, values and hash function, as many elements as the load limit allows, in
any order that Robin Hood's rule allows. After one call each key has what it
should have, and the map is sound again. It is a second method, bit for bit, on
the code as it is built.

---

## Triple-prover rationale

Canon-C's verification baseline uses three SMT provers in sequence:
**Alt-Ergo 2.6.3**, **Z3 4.15.2**, and **CVC5 1.2.1**. WP invokes them
in that order, falling through on timeout. Each prover handles a
different class of goal well:

- **Alt-Ergo 2.6.3** — fastest on linear integer arithmetic and
  first-order ACSL contracts. Discharges the majority of non-Qed
  goals in milliseconds.
- **Z3 4.15.2** — stronger on nonlinear integer reasoning (e.g. the
  division-based overflow checks in `checked_mul_isize`) and on goals
  involving arrays and quantifiers.
- **CVC5 1.2.1** — contributes additional proofs on goals where
  Alt-Ergo and Z3 time out. Observed contributions: 3 goals on
  checked.h, 3 goals on ptr.h, 5 goals on memory.h, 3 goals on
  arena.h, 10 goals on pool.h, 9 on region.h discharged by CVC5 that neither Alt-Ergo nor Z3 could close.

The practical consequence: **every remaining unproved goal on the
in-place headers (2 on checked.h, 15 on bits.h, 10 on ptr.h, 15 on
slice.h, 43 on memory.h, 89 on arena.h, 113 on pool.h, 112 on region.h)
is demonstrated triple-prover-resistant**. This is a stronger
certification-evidence statement than dual-prover resistance — the goals
are genuinely limited by WP's encoding, integer theory, or stdlib
feature gaps, not by prover strength.

> **Correction (2026-10-20, VERIFY-039).** The counts above are the
> baselines'; at CI #1373 those units pin 2, 12, 6, 8, 31, 33, 34 and 39. And
> not every goal among them was limited by WP's encoding, theory or feature
> gaps: VERIFY-039 found some false for calls the contracts admitted, bits.h's
> four shifted postconditions (G15), ptr.h's two calls and six pointer
> postconditions (G16), slice.h's five libc preconditions (G17), memcmp's
> danglingness at its callers (G13), the handler's pair (G14), the allocators'
> two frames (G18) and seventeen of region.h's own (G19, G20). Each was
> repaired, and every goal pinned unproved now is argued true for every
> admitted call under a block that names its obstacle, the verifier's or a
> clause the specification does not or cannot state; in vec's and the queue's
> units, five clauses whose value C leaves undefined at some admitted calls
> are argued wherever C defines them (see the note under the summary card;
> four since VERIFY-040 round 1 and none since round 2, CI #1375).
> Resistance is also a per-run observation: at CI #1369's first attempt a
> prover proved within the limit a pinned goal of the queue's that the re-run
> did not (G21).

option's 34 residuals are a distinct class and are deliberately *not*
lumped into the triple-prover-resistant set above:
function-pointer-dispatch feature-gap goals (no `calls` clause for an
arbitrary callee; `\valid_function` unimplemented in Frama-C 29), the
same class as region_end's opaque-hook dispatch (VERIFY-011 category 1).
These are also not prover-strength residuals — additional solver power
would not close them — but the limiting factor is WP's missing
indirect-call support rather than its integer or stdlib theory, so they
are characterized as a verifier feature gap rather than as
triple-prover-resistant. error.h carries no residuals at all.

> **Correction (2026-10-20, VERIFY-039 G11, G14 and G19).** Option's own 32,
> like result's 28 and `region_end`'s hook goals, were not a verifier feature
> gap; the other two of option's 34 were the handler's pair, false as written
> (G14). The contracts claimed, for every callback or hook they admitted,
> termination, no exit, writes within their frames and a valid function
> pointer, and a callback that loops, exits, writes outside the frame or is
> not a valid function falsifies each claim, whatever a verifier implements.
> Since G11's and G19's repairs the contracts require a valid function where
> they call one, and make the other claims only where nothing is called. What
> is left of the combinators' is the run-time check that a pointer is a valid
> function, true for every admitted call and unproved because WP 29 does not
> implement `\valid_function`; what is left of `region_end`'s is three goals
> that need the hook rule, which no clause can state of code behind a pointer,
> and two that read the loop counter, which WP loses across the call.

### CVC5 installation note

The opam `cvc5` package (currently 1.3.0) ships only the OCaml library
bindings used by Frama-C plugins, not the standalone CLI binary that
Why3 needs for `-wp-prover cvc5`. The Canon-C CI installs the prebuilt
CVC5 1.2.1 binary directly from the official cvc5 GitHub release and
registers it with Why3 using `why3 config add-prover` (Why3 1.7.2's
auto-detection regex only recognizes CVC5 1.0.x, so manual registration
is required). See the composite action `.github/actions/framac-setup/action.yml`,
which every proof job uses, for the complete installation and registration
procedure.

---

## Verification roadmap

### core/primitives/ (complete)

| Header       | Status           | Proved    | Notes                              |
|--------------|------------------|-----------|------------------------------------|
| checked.h    | ✅ Verified       | 768/768 | VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); none left, where two were argued by hand |
| saturating.h | ✅ Fully verified | 963/963   | 100% automatic; pinned by VERIFY-316, at x86_64 alone |
| bits.h       | ✅ Fully verified | 757/757   | 745 automatic, and the 12 documented residuals, all true (VERIFY-003, VERIFY-039 batch 6), proved in Coq as WP states them, at x86_64 and the nine machine models (VERIFY-061, `12 · Coq: bits.h`); 15 residuals before VERIFY-039 G15 closed three false postconditions |
| compare.h    | ✅ Fully verified | 268/268   | 100% automatic, 0 timeouts         |
| compare.h's order | ✅ Fully verified | 3156/3156 | its 24 comparators as total orders, of their code, through a driver (VERIFY-084; "compare.h's comparators as total orders", above) |
| ptr.h        | ✅ Verified       | 981/985 | VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); before it VERIFY-058's 1954/1960, the full run with checked.h's goals: CI #1373's 1952/1958 and ptr_elem's and ptr_elem_const's two `in_object` calls, proved; 6 documented residuals, all true: checked.h's 2 and `align_up`'s and `align_down`'s formulas (VERIFY-039's fixed-width block), and `align_padding`'s formula and `ptr_align_padding`'s bound (VERIFY-008 Category 2); 16 before VERIFY-039 G14 and G16 closed the handler's pair, two calls and six pointer postconditions, none of which held for every admitted call; own baseline 1729/1739 with 10 (VERIFY-006), not re-measured after VERIFY-023 |
| types.h      | N/A              |           | Type definitions and their limits  |
| sizes.h      | N/A              |           | Constant definitions only          |
| memops.h     | N/A              |           | Declares the five `<string.h>` functions Canon-C calls, for a freestanding build (VERIFY-177), and has no ACSL of its own: under Frama-C, `<string.h>` is Frama-C's, whose specifications WP trusts and holds each call to (the header's "Formal verification"). No row until VERIFY-258 |
| lifetime.h   | ✅ Verified at level 4 only | 4/4 | **Enforced at CI #1275** (VERIFY-021; name-identical #1271/#1273/#1274, pinned 4/4 with 0 unproved). Layout convention plus one `CANON_LIFETIME_DEBUG`-gated function, `canon_lifetime_next_id_`, the single token generator consolidated from eleven private copies at CI #1243–#1245 (5b45aeb → ca909c7). The former N/A disposition — "one function, excluded from every verified configuration" — was retired on 2026-09-02 not by weakening the argument but by satisfying it: rather than annotate an untranslated block, a configuration that TRANSLATES it was added (`frama-c-lifetime`, `CANON_LIFETIME_DEBUG` + `CANON_LIFETIME_NO_ATOMICS`, ladder level 4). **Levels 1–3 remain excluded permanently** — WP has no concurrency model for `atomic_fetch_add_explicit`, `__atomic_fetch_add` or `_InterlockedIncrement64` — and the contract is `#if`-gated on level 4 so it cannot acquire authority over them. Note the asymmetry: the verified path is the only one that is NOT race-free; verification followed the tool's reach, not the risk. Claim is `ensures \result != REGION_ID_STATIC` only. **No `assigns` clause: it cannot be written.** `counter_` is a function-local static and so is not in scope where a function contract is parsed; `assigns \nothing` would be FALSE (the historical defect, two of the eleven superseded copies) and hoisting the variable would verify a different program, so no frame is claimed and WP assumes `\everything` (VERIFY-021 F1, a specification-strength ceiling in the VERIFY-020 F4 family). Instrument integrity only — says nothing about whether callers obey the borrow discipline (issue #7). Zero inherited residuals (closure is `<stdbool.h>` + types.h), so nothing here bears on the composition result. Atomic-ladder deviation: MISRA-DEV-018; concurrency contract: docs/thread-safety.md. MCDC-013 (1/2 outcomes, one platform-dead justification row). Exercised through `lifetime_test.c`, `lifetime_token_test.c`, borrow_test.c and per-container tests. CBMC checks levels 1, 2 and 4 with one thread, for every value of the counter: never `REGION_ID_STATIC` (VERIFY-218), and since OWN-004 two calls in a row give two ids, each a count and the address of its counter (VERIFY-384). |
| contract.h   | ✅ Annotated      |           | Handler contract used by ptr.h; since VERIFY-039 G14 it states `terminates \false;` and its loop carries no invariant, so no unit pins a handler goal. CBMC checks the three functions as built, hosted and freestanding, the handler's stdio body and `contract_fail_` included (VERIFY-218) |

### core/ (complete)

| Header       | Status           | Proved    | Notes                                                                  |
|--------------|------------------|-----------|------------------------------------------------------------------------|
| slice.h      | ✅ Verified       | 531/539   | VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-396's pin (+20, what slice.h's comparisons say of the bytes, proved); 8 documented residuals at CI #1373, memcmp's danglingness at the four functions that call it, true since VERIFY-039 G13 (VERIFY-008 Category 3); 15 before VERIFY-039 G14 and G17 closed seven that did not hold for every admitted call (VERIFY-007/-012); MC/DC 72/72 since VERIFY-400, MCDC-002 retired. CBMC checks the forty-one functions, DEFINE_SLICE's at `i32` and at a struct of three bytes, on three paths, equality in full (VERIFY-227) |
| memory.h     | ✅ Verified       | 2105/2134 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+35 goals, +35 proved: what a call that works leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+2, ptr.h's in_object calls, proved);  31 documented residuals at CI #1373: 14 inherited (checked.h 2, ptr.h 4, slice.h 8) + 17 own (VERIFY-008 Categories 1 to 3, and `mem_is_aligned`'s two under VERIFY-039's block on a clause the specification omits); 43 at VERIFY-023 (VERIFY-008/-012), each step since in the job's pin comment. CBMC checks the twenty-seven functions on ranges of up to 16 bytes, among them what eleven of the seventeen own residuals state, all but the six of danglingness (VERIFY-219) |
| arena.h      | ✅ Verified       | 2862/2893 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+111 goals, +111 proved: what a call that works leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, ptr.h's and arena.h's in_object calls, proved);  33 documented residuals at CI #1373: memory.h's 31, inherited, + 2 own, the zero-content `ensures` of `arena_alloc_zero` and `arena_alloc_aligned_zero`, filed under VERIFY-017's byte-view block since VERIFY-039's batch 5 retired VERIFY-009 Cat 2c; formerly 50 (CI #1350), 79 (VERIFY-033/034), 83 (VERIFY-009/-012/-023); VERIFY-036 and VERIFY-039 closed the rest, each step in the job's pin comment; MCDC-003. CBMC checks the twenty-three functions for any arena its invariant allows, release and debug (VERIFY-220) |
| pool.h       | ✅ Verified       | 3384/3415 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+120 goals, +120 proved: what a call that works leaves); VERIFY-407's pin (+8 goals, +8 proved: what a refused call leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-386's pin (the resets allocate no more, 31 goals fewer, and the division bound proved, so that its 33 residuals are all arena.h's, inherited); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-363's pin (+5, `pool_init`'s pool untouched on failure, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+19, the in_object calls of ptr.h, arena.h and pool.h, proved);  34 documented residuals at CI #1373: arena.h's 33, inherited, + 1 own, VERIFY-010 Cat 2a's division bound; formerly 51 (CI #1350), 91 (VERIFY-033/034), 95 (VERIFY-010/-012/-023); VERIFY-036 and VERIFY-039 closed the rest, each step in the job's pin comment; MCDC-004. CBMC checks the twenty-one functions for any pool of up to 32 slots of up to 512 bytes, release and debug, and the division bound in another form (VERIFY-221) |
| region.h     | ✅ Verified       | 3045/3079 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+111 goals, +111 proved: what a call that works leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-394's pin (+1 proved, `region_end`'s variant, asked for where the call is claimed to end; 36 residuals, 3 own); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-386's pin (+12: a hook leaves the list before it is called; 37 residuals, 4 own, the two stores after a hook gone); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, ptr.h's and arena.h's in_object calls, proved);  39 documented residuals at CI #1373: arena.h's 33, inherited, + 6 own, each true for every admitted call (VERIFY-011 Categories 1 and 2, and VERIFY-039's block on what a hook keeps); formerly 73 (CI #1350) with 23 own, 17 of which VERIFY-039 G19 and G20 closed, fourteen of them not holding for every admitted call; 102 (VERIFY-033/034), 106 (VERIFY-011/-012/-023); MCDC-005, whose outcome is reachable through the API (VERIFY-039 G20). CBMC checks the twelve functions for any Region, on five paths, `region_end` with two hooks that keep the rule (VERIFY-222) |
| scope.h      | N/A              |           | Macro-only header; DEFER expands at call sites, no static inline functions to verify. scope_test.c locks the exit-method table to regression tests. |
| ownership.h  | Not WP-verified; CBMC | | Annotation macros expand to T (no behavior). DEFINE_OWNED(T) and DEFINE_BORROWED(T) generate eight functions per type, with no contract: no WP unit proves them, and `docs/vmacros.md` lists their disposition as open. Until VERIFY-258 this row read N/A, the eight following "the DEFINE_SLICE(T) disposition", which VERIFY-025 had changed: DEFINE_SLICE's contracts are proved under `-CC`. ownership_test.c covers Widget and Complex instantiations. CBMC checks the eight functions at `i32`, on two paths, as built and under `CANON_NO_REQUIRE` (VERIFY-228) |

*Every row of the four tables brought to the pins CI #1373 confirmed
(2026-10-20, VERIFY-039, the main pass's docs-only sweep), and bitset given
its row in the data/ table. This note read, from 2026-10-10, that the rows for
arena.h, pool.h and region.h were at CI #1350's pins and the rows for ptr.h,
memory.h, vec, priority_queue.h and stringbuf.h stale; since then every row's
pin has moved but checked.h's, compare.h's, error.h's and lifetime.h's. The
summary card at the top is recomputed from the same pins. The per-header
Summary cards keep their baselines' figures; under the card of each unit whose
pin has moved, a dated note gives its pin at CI #1373. The pins in
`.github/workflows/cmake-multi-platform.yml` were the authority; since
VERIFY-050 the pins are in `proofs-core.yml`, `proofs-semantics.yml` and
`proofs-data.yml`, and the per-unit figures of record are those of
`docs/traceability.md`'s proof table.*

### semantics/ (complete)

| Header       | Status           | Proved    | Notes                                                                  |
|--------------|------------------|-----------|------------------------------------------------------------------------|
| error.h          | ✅ Verified  | 67/67   | VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); 100% automatic, 0 residuals; default Typed model; calibration baseline for the layer |
| option (driver)  | ✅ Verified  | 222/228 | First driver-verified Shape-B module (VERIFY-014); 6 residuals at CI #1373, the run-time checks that a callback is a valid function, unproved because WP 29 does not implement `\valid_function`, the six combinators they are in checked by CBMC at `int` since VERIFY-260 (`tools/cbmc/option.c`); 189/223 with 34 when enforced (2 inherited + 32 own), of which VERIFY-039 G11 and G14 closed 28 that did not hold for every admitted callback or were false as written; default Typed model; MCDC-006; cover TU `option_cover.c` |
| result (driver)  | ✅ Verified  | 207/213 | Second driver-verified Shape-B module and first union-typed module (VERIFY-015); 6 residuals at CI #1373, the run-time checks that a callback is a valid function, the five combinators they are in checked by CBMC at `(int, VErr)` since VERIFY-260 (`tools/cbmc/result.c`); 185/215 with 30 when enforced (2 inherited + 28 own), of which VERIFY-039 G11 and G14 closed 24 that did not hold for every admitted callback or were false as written; union-model standing hypothesis (all union goals proved); default Typed model; MCDC-007 (clean 28/28); cover TU `result_cover.c` |
| borrow.h         | ✅ Verified  | 1609/1621 | VERIFY-413's pin (+1 goals, +1 proved: what a call that works leaves); VERIFY-400's pin (+122 goals, +122 proved: what a read-only view's five functions do, three lengths, and what borrowed_str_eq compares); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+20, what slice.h's comparisons say of the bytes, proved); CBMC checks the two equalities its four own goals are in, `borrowed_bytes_eq` and `borrowed_str_eq`, for any views of up to 8 bytes (VERIFY-262, `tools/cbmc/borrow.c`).  Fourth semantics/ module, second verified in place (VERIFY-016): 24 non-macro functions annotated in place, `DEFINE_BORROWED_SLICE`'s contracts in its body, proved under `-CC` at `i32` since VERIFY-025 (`7`, family borrow), as DEFINE_SLICE's are (this row called it parked until VERIFY-258); 14 residuals at CI #1373: 10 inherited (slice.h's 8 memcmp-danglingness goals and checked.h's 2) + 4 own (memcmp danglingness at `borrowed_bytes_eq` and at `borrowed_str_eq`'s call to `str_equal`); the 12 danglingness goals true since VERIFY-039 G13's repair and filed under VERIFY-008 Category 3, checked.h's 2 under VERIFY-039's block on fixed-width arithmetic; 19 when enforced (17 inherited + 2 own memcmp-danglingness residuals) — no new residual class; Typed+Cast; verified config `CANON_LIFETIME` off (OWN-001 §7); MCDC-008 (36/38 ceiling post-Commit-9 surface, first named-assert closure) |
| diag.h           | ✅ Verified  | 3090/3090 | VERIFY-386's pin (+13, `diag_push` keeps the root cause, proved); VERIFY-196's pin (+4, `diag_print`'s depth read once, VERIFY-195, each proved; +2 at VERIFY-173, `error_message`'s case for `ERR_EMPTY`).  Fifth semantics/ module, third verified in place — layer complete (VERIFY-017): 13 functions annotated in place, the four `DIAG_*` call-site macros parked per `docs/vmacros.md`; no residual since VERIFY-087, which made `diag_init` an initializer where it called `memset`, whose precondition, false in WP's typed model, was the last own residual and made WP's proofs past it of nothing; 1 own libc byte-view residual from VERIFY-073, which made the overflow shift a loop of frame copies and the earlier frames' postconditions whole (8 at CI #1373, the memmove's 7 among them) and none inherited, the contract.h handler pair, false as written, having closed at VERIFY-039 G14; 10 when enforced (2 inherited, the handler pair — smallest inherited surface of any residual-carrying header — + 8 own) — no new residual class; Typed+Cast originated by diag.h's own casts; two documented trusted stdio axioms (`-variadic-no-translation`); MCDC-009 (84/86 ceiling, second named-assert closure + first libc-environmental permanent outcome) |

**The semantics/ layer is complete.** diag.h shipped as the fifth and
final semantics/ module (see its section above, VERIFY-017): 13
functions verified in place under the default configuration, with the
four `DIAG_*` call-site macros parked per `docs/vmacros.md` — the
slice.h/borrow.h in-place-surface + parked-family structure. Its run
originated (rather than inherited) the `Typed+Cast` model, carried the
smallest inherited surface of any residual-carrying header (the
contract.h handler pair alone — composability confirmation #7), added
no new residual class, and introduced the project's first **trusted
stdio axioms** — two documented `__FRAMAC__`-gated assumed
specifications whose environmental assumption is cited by both
evidence streams (VERIFY-017 / MCDC-009 outcome 2). Its pinning
chronology (d8566d5/#1132 → 1597a51/#1133 → bb269f9/#1134) also produced the cleanest
methodology validation to date: the 10-goal residual set and both
roll-calls were predicted from goal-by-goal classification before the
pinning run and confirmed 10-for-10 with zero goals outside the
documented set — the residual classes are now demonstrably predictive
across new headers, not merely descriptive. borrow.h preceded it as
the fourth module (VERIFY-016, composability confirmation #6); option
and result shipped as the first two driver-verified Shape-B modules
(VERIFY-014/-015), confirming the driver + cover-TU template end to
end, with result additionally establishing the first union-typed proof
and the first clean Shape-B MC/DC audit (MCDC-007). vec has since
shipped as the third driver-verified module and the first in data/
(VERIFY-018 / MCDC-010 — see its section below); the remaining
Shape-B modules (deque, fold — see `docs/vmacros.md`) follow the same
driver + cover-TU template, with MCDC-007's forward note governing
their audit expectations and VERIFY-018's method lessons (split patch
first; composition before contract-weakening; three-run pinning
discipline) recorded for deque.

> **Correction (2026-10-20).** The 10-goal set was not predicted by name:
> `docs/traceability.md`'s correction of 2026-08-09 records that the committed
> pre-run artifact predicted its shape, and that of the 10 only the 2
> inherited were named in advance. Those 2 were contract.h's handler pair,
> which VERIFY-039 G14 found false as written; they closed at CI #1368.

### data/ (vec, deque, bitset, priority_queue.h, range.h, stringbuf.h, vec_range.h, vec_fmt.h, stack.h, array.h, hashmap and queue.h enforced; convenience/ reviewed)

| Header       | Status           | Proved    | Notes                                                                  |
|--------------|------------------|-----------|------------------------------------------------------------------------|
| vec (driver) | ✅ Verified  | 5042/5133 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+115 goals, +115 proved: what a call that works leaves); VERIFY-407's pin (+208 goals, +208 proved: what a refused call leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); VERIFY-062's (+8, the pointer NULL exactly when the capacity is 0, proved); VERIFY-059's (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, ptr.h's and arena.h's in_object calls, proved).  CBMC checks the six functions its 48 own goals are in, `fill`, `insert`, `remove`, `append_array`, `alloc` and `free`, at `int`, on vectors of up to 8 elements, an allocation's of any capacity, against what `vec_impl.h` says each does (VERIFY-259, `tools/cbmc/vec.c`).  Third driver-verified Shape-B module, first data/-layer module, first driver on Typed+Cast (VERIFY-018, enforced CI #1154; ratcheted CI #1202 and CI #1247/43a46b1 for the F4 closure; baseline CI #1152; report-only #1150–#1151): 37 generated functions via the DEFINE_VEC_STRUCTS/FUNCTIONS split (F3); 93 residuals at CI #1375: memory.h's 31 and arena.h's 2, inherited, option's 6 and result's 6 at (Bool, Error), the run-time checks on the callbacks' pointers since VERIFY-039 G11, and 48 own, each filed by name (VERIFY-039 batch 1), `swap`'s proved since VERIFY-040 round 1 and `extend`'s frame stated as postconditions since round 2; 94 at CI #1374; 95 at CI #1373; 184 at VERIFY-035 (5337/5521), 196 at CI #1247, each step since in the job's pin comment: 123 inherited byte-identically (largest TU to date; 91 core = arena.h's set verbatim, 32 option mod prefix) + 73 subject-side (53 own across 4 categories incl. the new macro-body-loop class (g) forward-flagged for deque, + 20 fresh result(Bool, Error) instantiation, the F4 pair having been removed by contract at CI #1247 — VERIFY-018 Correction note 2026-07-16 and DEMONSTRATED note 2026-08-17); zero own fn-pointer-dispatch goals; MCDC-010 (155/158 ceiling, U1/U2 WP-corroborated infeasible + U3 heap-environmental; third attribution variant); facade views measured but not yet WP-driven (follow-up); `_range`/`_fmt` extensions deferred |
| deque (driver) | ✅ Verified  | 1838/1850 | VERIFY-413's pin (+28 goals, +28 proved: what a call that works leaves); VERIFY-407's pin (+155 goals, +155 proved: what a refused call leaves); VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved).  Fourth driver-verified Shape-B module, second data/-layer module, first data/-layer driver on plain **Typed** (VERIFY-019, enforced CI #1238; baseline #1234; name-stable #1237; re-confirmed #1239–#1240): 24 generated functions via the DEFINE_DEQUE_STRUCTS/FUNCTIONS split (VERIFY-018 F3's checklist item, landed CI #1225 with byte-identical expansion verified first); **zero core-substrate inheritance** — the first module whose inherited surface is SMALLER than its predecessor's, composability tested in the converse direction; 12 residuals at CI #1374: option's 6 and result's 6 at (Bool, Error), the run-time checks on the callbacks' pointers since VERIFY-039 G11, and no own, `swap`'s five proved since VERIFY-040 round 1; 17 at CI #1373, 5 of them own, `swap`'s, true and filed under VERIFY-039's block on a struct stored from an initialised local; 67 when enforced: 2 handler + 32 option (inheritance) + 28 fresh result(Bool, Error) + 5 own (swap cluster only); class (g) macro-body-loop **withdrawn** before the run (a ring shifts nothing); **memory-model invariant** (VERIFY-019-M); closed VERIFY-018 F4; MCDC-011 (82/82, 100%, zero justification rows) |
| bitset       | ✅ Verified | 4314/4387 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-422's pin (+36 goals, +35 proved: which bits and, or and xor leave); VERIFY-413's pin (+55 goals, +55 proved: what a call that works leaves); VERIFY-400's pin (+122 goals, +122 proved: what a read-only view's five functions do, three lengths, and what borrowed_str_eq compares); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-386's pin (+23, `bitset_or` clears the padding, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+2, ptr.h's in_object calls, proved).  CBMC checks the twelve functions its 21 own goals are in, against what `bitset.h` says each does, on bitsets of up to 192 bits (VERIFY-261, `tools/cbmc/bitset.c`).  Fifth driver-verified module, third data/-layer module (VERIFY-020; enforced CI #1260, ratcheted CI #1265, gate wired at CI #1285): 32 functions contracted in place behind an interposition driver; 74 residuals at CI #1375: memory.h's 31, bits.h's 12, borrow.h's 4 and option's 6 at `usize`, inherited, + 21 own, each filed by name (VERIFY-039 batch 3), `bitset_init`'s two proved since VERIFY-040 round 1 and `bitset_assign`'s two since round 2; 76 at CI #1374; 78 at CI #1373; 163 when enforced, 71 own, the largest own set among the driver-verified modules then; F4 specification-strength inheritance; MCDC-012 (134/138 since VERIFY-040 round 2, 130/134 before) |
| priority_queue.h | ✅ Verified | 4210/4246 | VERIFY-428's pin (-9 goals, -9 proved: mem_swap takes two regions of any size); VERIFY-427's pin (+198 goals, +198 proved: the order of the queue's elements, and that no call loses one, for any comparator); VERIFY-413's pin (+45 goals, +45 proved: what a call that works leaves); VERIFY-407's pin (+44 goals, +44 proved: what a refused call leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-365's pin (+20, the comparators' exact results at `f32` and `f64`, proved); VERIFY-362's pin (+40, the integer comparators' exact results, proved); CBMC checks `pq_cmp_`, its one own goal's function, the comparator called once with the two elements and the context (VERIFY-262, `tools/cbmc/priority_queue.c`); its 17 typed functions are proved at `int` by the `-CC` family `pq`, 215 / 223 (VERIFY-369).  VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); VERIFY-059's (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+23, the in_object calls of ptr.h and the queue, proved).  First in-place (Shape A) data/-layer module; its core operation calls a caller-supplied function pointer from inside its loops. Comparator proved as a **verified configuration**: a `calls` clause over compare.h's 24 built-ins makes `pq_cmp_`'s frame a theorem, not an axiom; caller-supplied comparators are outside the proof. Heap order NOT claimed (built-ins ensure only -1..1). 38 residuals at CI #1375: memory.h's 31 + result's 6, the run-time checks on the callbacks' pointers, + 1 own, the comparator's `\valid_function` check, the three copies between a caller's memory and the buffer proved since VERIFY-040 round 2, `regions_overlap` stated by `\separated`; 41 at CI #1373; 77 at VERIFY-035 (4521/4598); 71 when enforced (43 inherited + 22 result + 6 own), two of the six own being same-buffer slot goals, not pointer order, which VERIFY-039 G21 closed. Enforced at CI #1290, name-identical to #1289 (VERIFY-022). MC/DC 81/82, graduated to the per-line allowlist (MCDC-014). |
| range.h      | ✅ Verified | 1671/1677 | VERIFY-407's pin (+12 goals, +12 proved: what a refused call leaves); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); Module 18 and the **first prospective test of the saturation claim** (VERIFY-028 pre-registered, VERIFY-029 scored runs 1–2 and pre-registered run 3, VERIFY-030 enforced at CI #1317, name-identical to #1315/#1316). Shape A in place; thin driver interposes a contracted `option_isize` (F3 guard). Exact `range_count` proved over the whole `isize` domain. 8 residuals at CI #1373, **all inherited** (option's 6 run-time checks + checked.h's 2), **0 own**; 36 when enforced (32 option + 2 handler + 2 checked), VERIFY-039 G11 and G14 closing 28. F1/F2a/F2b/F3/F4 found by reading before the prover ran; **F5** a buffer overflow in `vec_range.h` downstream of F1. P1 (zero new arguments) held; P6 failed at run 2 — closed by a no-wraparound rewrite + two proved lemmas. MC/DC 61/62, 1 justified (MCDC-015). |
| stringbuf.h  | ✅ Verified | 4226/4261 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+120 goals, +120 proved: what a call that works leaves); VERIFY-407's pin (+53 goals, +53 proved: what a refused call leaves); VERIFY-400's pin (+122 goals, +122 proved: what a read-only view's five functions do, three lengths, and what borrowed_str_eq compares); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+67, what the comparisons say of the bytes and the appends of the characters, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-059's pin (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, ptr.h's and arena.h's in_object calls, proved).  Module 19 and the **second prospective test of the saturation claim** (VERIFY-031 pre-registered; VERIFY-032 scored run 2; VERIFY-033/034 closed A2 through arena.h's frame; VERIFY-035 enforced). 29 functions in place, Typed+Cast, no driver, first module with variadic definitions; 37 inherited at CI #1373 (arena.h 33 + borrow.h 4), **0 own**; 81 when enforced (arena.h 79 + borrow.h 2); zero new argument blocks; third trusted axiom (`vsnprintf`). Defects G1/G2/G3/G5/G6 fixed. MCDC-016 (136/138, two environmental rows). |
| vec_range.h  | ✅ Verified | 4600/4643 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+111 goals, +111 proved: what a call that works leaves); VERIFY-407's pin (+90 goals, +90 proved: what a refused call leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); VERIFY-079's (+4, the assertion `kept`'s four parts, proved); VERIFY-059's (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, proved).  Module 20 (VERIFY-041): in-place contracts under `-CC`, one clause in a driver; 45 unproved, none own. MCDC-017, 38/42. |
| vec_fmt.h    | ✅ Verified | 4678/4723 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+120 goals, +120 proved: what a call that works leaves); VERIFY-407's pin (+53 goals, +53 proved: what a refused call leaves); VERIFY-400's pin (+122 goals, +122 proved: what a read-only view's five functions do, three lengths, and what borrowed_str_eq compares); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+67, what the comparisons say of the bytes and the appends of the characters, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); CBMC checks `vec_int_to_stringbuf_cb`, its four own goals' function, against what vec_fmt.h says (VERIFY-262, `tools/cbmc/vec_fmt.c`).  VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); VERIFY-059's (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, proved).  Module 21 (VERIFY-042): in-place contracts under `-CC`; 47 unproved, 4 own, filed under VERIFY-042's two blocks. MCDC-018, 26/26. |
| stack.h      | ✅ Verified | 5292/5359 | VERIFY-428's pin (+24 goals, +24 proved: mem_swap takes two regions of any size); VERIFY-413's pin (+115 goals, +115 proved: what a call that works leaves); VERIFY-407's pin (+219 goals, +219 proved: what a refused call leaves); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+38, what slice.h's and memory.h's comparisons say of the bytes, proved); VERIFY-390's pin (+4, `mem_move`'s bytes, proved); VERIFY-376's pin (+12, `mem_copy`'s and `mem_swap`'s bytes, proved); VERIFY-173's pin (+2, `error_message`'s case for `ERR_EMPTY`, proved); VERIFY-062's (+8, vec's pointer NULL exactly when its capacity is 0, proved); VERIFY-059's (+12, ptr.h's bounds checks' results, proved); VERIFY-058's (+8, proved).  Module 22 (VERIFY-049): 14 macro-body contracts under `-CC`, enforced from run 3; 69 unproved, all cc-vec's, none own. MCDC-019, 5/6. |
| array.h      | ✅ Verified | 2018/2038 | VERIFY-421's pin (+6 goals, +6 proved: slice.h's four clauses, which the unit states of its own slices); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+20, what slice.h's comparisons say of the bytes, proved); CBMC checks the three functions its six own goals are in, `equal`, `as_bytes` and `as_cbytes`, at `(int, 8)` (VERIFY-262, `tools/cbmc/array.c`).  Module 23 (VERIFY-052): 20 macro-body contracts under `-CC`, enforced from run 3; 22 unproved, 16 inherited and 6 own, filed under VERIFY-017's byte-view block and VERIFY-008 Category 3: VERIFY-052's 24, as it predicted them by name, less the two `memset` preconditions VERIFY-087 removed, `zero` and `from_ptr` storing values of the element type. MCDC-020, 43/46 (42/46 before VERIFY-087). |
| queue.h      | ✅ Verified | 180/180 | Its fourteen functions, first in, first out, from the contracts of the deque's, in the family `queue` of `7` (VERIFY-413). Until then it was reviewed on the light treatment, as a wrapper of verified functions (VERIFY-051). |
| convenience/dynvec.h | Reviewed (light), not WP-verified | — | Heap vector (VERIFY-053). Not WP-verified by design: heap allocation is where WP's reasoning is weakest (VERIFY-008 Category 1). Fixed: unchecked byte-count products (heap overflow) and `extend` from its own buffer (use after free). Evidence: tests, fuzzing, sanitizers, Valgrind; and since VERIFY-387 CBMC on each of its twenty-four functions at `int`, on vectors of up to 3 elements, each allocation succeeding or not: what it holds after each call, nothing used or freed after it was freed, nothing left allocated (`tools/cbmc/dynvec.c`). MC/DC 120/120 of `dynvec_cover.c`. |
| convenience/smallvec.h | Reviewed (light), not WP-verified | — | Inline-first vector (VERIFY-053). Fixed: a pointer into `init`'s dead stack frame, which the tests had patched around; the quick start's missing vec requirement; `as_vec`'s empty view. Evidence as dynvec, CBMC on its twenty-four functions among it, inside, spilled to the heap and into an arena (VERIFY-387, `tools/cbmc/smallvec.c`). MC/DC 100/100 of `smallvec_cover.c`. |
| convenience/dynstring.h | Reviewed (light), not WP-verified | — | Heap string builder (VERIFY-053). Fixed: appending its own text (use after free) and `reserve` leaving it unterminated. Evidence as dynvec, CBMC on its twenty-three functions among it, the text given its own from any place on (VERIFY-387, `tools/cbmc/dynstring.c`). MC/DC 124/124. |
| hashmap      | ✅ Verified | 3495/3535 | VERIFY-421's pin (-13 goals, -14 proved: as many as CI counted, and one inherited goal more that no prover finds here); VERIFY-414's pin (-409 goals, -408 proved: the order of the slots, and which element a call finds); VERIFY-400's pin (+121 goals, +121 proved: what a read-only view's five functions do, and three lengths); VERIFY-399's pin (-987 goals, -985 proved: checked.h's at i64 more, at isize fewer, checked_add's two proved); VERIFY-396's pin (+20, what slice.h's comparisons say of the bytes, proved); CBMC checks `hm_home`, its one own goal's function, the mask (VERIFY-262, `tools/cbmc/hashmap.c`).  VERIFY-356's pin (+26, all proved: `insert` gives a key the map has its new value at the load limit too, found by `get_or_null`); VERIFY-187's before it (+4: each probe loop's frame counted at the entry, `map->slots[0 .. \at(map->capacity, Pre) - 1]`, and the four frame goals it left proved, by Qed); VERIFY-176's before it, VERIFY-175's change as its run measured (−9, `insert`'s `is_new_key`, never false, removed, and with it the parts its dead branch split off, six postconditions', two of the frame's and one of the default exits clause's, each proved); VERIFY-173's before it (+2, `error_message`'s case for `ERR_EMPTY`, proved).  Module 24 (VERIFY-054 fixed it first; VERIFY-055 proved it; VERIFY-056 repaired a defect found after that, `remove` on a full map at capacities 1 and 2): 19 functions contracted in place under `-CC`, a shape invariant per map; enforced from VERIFY-056's run 3; 46 unproved, 40 inherited and 6 own (two masks, VERIFY-039's fixed-width block; four frame goals, VERIFY-056's block). `hashmap_range.h` and `hashmap_fmt.h` are outside the unit; CBMC checks all sixteen functions on any sound map of up to 4 slots (VERIFY-412, `tools/cbmc/hashmap_typed.c`). |
| hashmap_range.h, hashmap_fmt.h | Not WP-verified | — | `hashmap_collect_keys`, `hashmap_collect_values`, `HASHMAP_FOR_EACH` and `hashmap_to_stringbuf` (VERIFY-054): hashmap's driver includes `hashmap.h` alone. Evidence: tests (`HASHMAP_FOR_EACH`'s since VERIFY-382), sanitizers, MC/DC 16/16 and 18/18. |

### algo/ (answers proved, contents in part)

| Module | Functions | Proved | What its contracts state | MC/DC |
|--------|----------:|-------:|--------------------------|------:|
| any_all | 4 | 96/100 | the answer: whether one element matches, or all | 8/8 |
| filter | 2 | 144/146 | how many elements it keeps, each a copy of an input element at its own index or a later one; not which | 12/12 |
| find | 3 | 152/159 | the answer: the first match, or that there is none | 10/10 |
| fold | 2 | 49/51 | the accumulator: what the step makes of each element in turn; and where a fold that can fail stops | 14/14 |
| map | 4 | 113/117 | the whole result: element i is what the mapping makes of element i | 4/4 |
| reverse | 4 | 108/109 | the whole result: element i after is element len - 1 - i before; and whether an array is a palindrome | 10/10 |
| search | 11 | 278/281 | the answers: the bounds, the match, the range of equal elements | 22/22 |
| sort | 8 | 776/779 | the array in order, no element after the next, with the elements it had, each as many times; not that equal ones keep their order; and whether an array is sorted | 38/38 |
| unique | 2 | 106/107 | how many elements it keeps, each a copy of an input element at its own index or a later one; not which | 8/8 |

Forty functions: the 21 generic ones of eight `*_impl.h` files, for elements of
any size, with contracts since VERIFY-370, and the 19 typed ones that the
modules' macros make, fold's two among them, proved at `int` since VERIFY-374.
They hold for any predicate or comparator that writes nothing; any mapping that
writes one element, made of the element it is given and of its context; and any
fold's step that writes the accumulator, made of what it held, of the element
and of the context (VERIFY-383). Each module has a driver,
`vmacros/vdrivers/<module>_verify.h`, and a family of its name in
`7 · Proofs: -CC`, which holds it to its pin (VERIFY-375). What is left is
argued there and in VERIFY-371: 23 calls of a callback, whose pointer WP cannot
say is a function, and `algo_find`'s four of `mem_copy`. `algo_sort` states
since VERIFY-388 that it leaves the array in order, with the elements it had,
and is held to that push's figure since VERIFY-394, the calls of the comparator
the three goals left. The lemmas that these proofs use, WP proves
only where it is asked for them, and no job did until VERIFY-388: the family
`lemmas` below does. Its first run left one, that elements whose bytes are what
they were have the values they had (`algo_held_bytes`): two steps lead to it
since VERIFY-394, and with them CI proves all 79, and holds them
(VERIFY-398).

**By the other tools.** CBMC checks each function's whole result, the contents
that the contracts leave out with it: the generic ones on arrays of up to 5
elements, the longer sorts of 10 and 16 (`tools/cbmc/algo.c`), the typed ones
on slices of up to 4 ints (`tools/cbmc/algo_typed.c`). CPAchecker holds each
free of signed overflow (VERIFY-373, VERIFY-377), and decides none of their
claims. Eva runs a program that calls them, at the ten machine models
(`tools/eva/programs/algo.c`, VERIFY-372). The macros `ALGO_FOLD` and
`ALGO_FOLD_RESULT`, which make no function, are tested and measured.

### The -CC families

What `7 · Proofs: -CC` proves beside `algo/`: the contracts written in the
bodies of macros, through drivers that use the macro and add no contract
(VERIFY-025). The first seven prove again, from the macro, what a driver of `4`
to `6` proves from contracts of its own, or the macro's functions that no other
job proves; `vec_slice`, `pq` and `queue` run WP on the functions they name alone. The
others below `queue` hold no function of the library's: `callers`,
`hashmap_callers` and `pq_callers` are 32 that use it; `data_lemmas`,
`hashmap_facts` and `pq_facts` are what the proofs of the queue, of the hash map
and of the priority queue's callers stand on; and the rest belongs to `algo/`'s
proofs and `util/`'s. The names left unproved are in `vmacros/vdrivers/cc_pins/`.

| Family | Functions | Proved | What it proves |
|--------|-----------|-------:|----------------|
| slice | `DEFINE_SLICE`'s 14 | 730/738 | at `i32`, with slice.h's own 27 |
| result | 17 | 207/213 | `CANON_RESULT(int, VErr)`'s |
| option | 16 | 222/228 | `CANON_OPTION(int)`'s |
| borrow | `DEFINE_BORROWED_SLICE`'s 9 | 1953/1965 | at `i32`, with borrow.h's own 24 |
| vec | 37 | 5091/5158 | `DEFINE_VEC(int)`'s, `fill`'s loop with its annotations |
| deque | 24 | 1838/1850 | `DEFINE_DEQUE`'s at `int` |
| vec_struct | 37 | 5089/5156 | the vector and Option at a struct of 16 bytes (VERIFY-037, VERIFY-038) |
| vec_slice | 3 | 83/84 | `DEFINE_VEC_SLICE`'s views at `int` (VERIFY-369) |
| pq | 17 | 238/246 | `DEFINE_PRIORITY_QUEUE`'s typed functions at `int` (VERIFY-369), which pass the queue's order on (VERIFY-427) |
| queue | 14 | 180/180 | `DEFINE_QUEUE`'s at `int`: first in, first out, from the deque's contracts (VERIFY-413) |
| callers | 23 | 338/338 | what a caller can prove from the contracts alone: five go on after a call that a full container refused (VERIFY-407), seventeen with what a call gave them (VERIFY-413), and one asks two joined bitsets for a bit of each (VERIFY-422) |
| data_lemmas | none | 52/54 | every lemma that `data/`'s families use, and the hash map's; and that two claims false on purpose are not proved (VERIFY-413, VERIFY-414) |
| hashmap_facts | 5 | 85/85 | what the hash map's lemmas take as axioms, each by a loop, in functions that nothing calls (VERIFY-414) |
| hashmap_facts_lemmas | none | 4/4 | the three lemmas that `hashmap_facts` uses, in its driver (VERIFY-414) |
| hashmap_callers | 6 | 96/96 | what a program can prove of a map it uses, from the contracts alone, for any hash function (VERIFY-414) |
| pq_facts | 2 | 31/31 | what the priority queue's callers take as axioms, each by a loop, in functions that nothing calls: no element comes before the front, and a value that is counted is some element's (VERIFY-427) |
| pq_callers | 3 | 49/49 | what a program can prove of a queue it uses, from the contracts alone, for any comparator that is an order: two pops come in order; what a pop gives does not come after what was pushed before it; the front of a queue made of any elements comes after none of them (VERIFY-427) |
| pq_callers_lemmas | none | 4/4 | the three lemmas that `pq_callers` uses, in its driver (VERIFY-427) |
| counted | 1 | 16/16 | that equal elements are counted alike, which the sorts' lemmas take as an axiom: by a loop, in a function that nothing calls (VERIFY-388) |
| lemmas | none | 79/81 | every lemma that `algo/`'s families use; and that two claims false on purpose are not proved (VERIFY-388) |
| intern_alike | 1 | 15/15 | that texts of the same bytes have the same hash, which the string pool's lemmas take as an axiom: by a loop, in a function that nothing calls (VERIFY-406) |
| intern_alike_lemma | none | 2/2 | the one lemma that `intern_alike`'s proof uses, in its driver, which no job proved until VERIFY-413 |
| util_lemmas | none | 46/49 | every lemma that `util/`'s families use; and that three claims false on purpose are not proved (VERIFY-390, VERIFY-406) |

### util/ (contracts proved, all checked by CBMC)

| Header | Contracts | Proved | MC/DC | Fuzzed | Notes |
|--------|----------:|-------:|------:|--------|-------|
| crc.h | 31 | 327/328 | 30/30 | yes | each CRC is its polynomial's division, bit by bit, for data of any length; and tested against the catalogue's check value and residue, AUTOSAR's seven against its specification's results (VERIFY-317) |
| file.h | — | — | 42/44 | no | the two misses, and those of `str/`, are explained in `docs/traceability.md` |
| log/log.h | — | — | 20/20 | no | |
| log/log_macros.h | — | — | — | no | macros alone, tested with log.h; the conditions of the checked ones are measured in `vmacros/coverage/callsite_cover.c` (VERIFY-382) |
| parse.h | 6 | 436/439 | 64/64 | yes | which text the C library reads, in which base, where the parser says it came, and that a failure gives no number |
| random.h | 8 | 128/133 | 28/28 | yes | PCG32's step and its number, and a bound kept; that a float drawn from a range lies in it, CBMC checks; tested against the numbers PCG's author publishes (VERIFY-328) |
| stopwatch.h | 7 | 59/59 | 2/2 | no | needs an operating system's clock; the ticks' conversion is the exact quotient, for any rate up to 18 GHz |
| str/intern.h | 8 | 348/351 | 32/32 | yes | the hash is FNV-1a's; and the pool gives one view for each text, a copy of it, and keeps those that it has given (VERIFY-406) |
| str/str.h | 9 | 270/270 | 49/50 | yes | each answer for strings of any length; the four functions that allocate have no contract |
| str/str_join.h | 2 | 539/540 | 43/46 | yes | `str_join`'s text, character by character; `cstr_join`'s memory and its end, its text CBMC's; `cstr_alloc_join` has no contract |
| str/str_split.h | 5 | 559/559 | 46/48 | yes | the parts are the text's runs, in order, all of them; and what each trim leaves |
| str/str_view.h | 5 | 241/245 | 22/22 | yes | each answer for views of any length |

Of `util/`'s 98 functions, 81 have a contract, for texts and data of any
length: 77 since VERIFY-390, and since VERIFY-406 the four of the string
pool's table. Each header has a driver,
`vmacros/vdrivers/<header>_verify.h`, and a family of its name in
`7 · Proofs: -CC`, but `str_join.h`, whose two functions have one each. Their
first run proved 2615 of 2634 goals and refuted none, and each family is held
to it since VERIFY-394; `random`'s to a second run, which VERIFY-394 asked for
(VERIFY-398), and `intern`'s to what VERIFY-401 measured. The other 17 have none:
those that allocate from the heap, of which WP reasons weakly; and those that
write to a stream or take a list of arguments, whose effects ACSL cannot say of
the C library. CBMC checks each of the 98 against what its header says (VERIFY-389): for every text, message and file of a
few bytes, for any generator and any time, and whatever the C library, the
system and the heap answer that the standard lets them. A program that uses all
but `file.h`'s goes through Eva, at the ten machine models, to its end at each
(VERIFY-391, VERIFY-393, VERIFY-398; `tools/eva/README.md` says why each thing
that Eva leaves open there holds). CPAchecker reads CBMC's harnesses of all but `log.h`:
it holds 85 of the 93 free of signed overflow, and leaves eight without a
verdict; and it holds the claims of `parse.h`'s six true, of five of
`random.h`'s eight and of five of `stopwatch.h`'s seven (VERIFY-394,
VERIFY-398). Each function was read against what its comment promises before,
and what did not hold was changed (VERIFY-328, VERIFY-329).

The goals that WP leaves, each true for every call that the contract admits:

| Function | Goals | What is asked | Why it holds |
|----------|------:|---------------|--------------|
| `crc_msb16_` | 1 | that `r << 1` fits an `int`, where `int` is wider than the register | `r` is 65535 at most, so the result 131070; WP knows no bound of a shift |
| `parse_i64`, `parse_u64`, `parse_f64` | 3 | that the end that `strtoll` and its kin give lies in the text | they stop at the terminator at the latest (C99 7.20.1.3, 7.20.1.4); Frama-C's contract of them says that it is the text's start or beyond, by any distance |
| `str_compare` | 4 | that the bytes given to `memcmp` are not dangling | a view's bytes can be read, by its own contract; WP has no model of `\dangling` ("slice.h", above) |
| `cstr_join` | 1 | that `""`, taken for a separator of NULL, is a string | its one byte is the terminator; WP does not read a literal's bytes |
| `intern_slot_` | 3 | that the bytes given to `str_equal` have been written, and are not dangling | the hash has read the bytes of the text that is asked for before; a slot's were copied there from such a text, and stay as long as the arena. That a text's bytes are written the contract leaves to the caller, as `str_valid` does; and WP has no model of `\dangling` |
| `random_u32` | 2 | that the rotation is below 32, and its complement | what is left of 64 bits after a shift by 59 is below 32, as is what a mask of 31 leaves; CBMC checks the number against PCG32's own for every state (VERIFY-389) |
| `random_range`, `random_f32_range`, `random_f64_range` | 3 | that a draw thrown away is drawn again only so often | the generator's period holds every draw, and no more than half of them are thrown away; no loop variant can say so |

`random`'s first run left five more: WP asked
that the results of `random_f32_range`'s and `random_f64_range`'s operations be
finite, which is no rule of C's where the arithmetic is IEEE 754's (C99 Annex F).
`max - min` may overflow, and the code asks whether it did: two of the five were
false for such bounds, and WP took them for granted in the branch that follows, so
that its goals proved nothing there. Since VERIFY-394 that check is off for this
header, as Eva's is, and CBMC checks both functions' results, in that branch too.

Every job that runs the tests runs theirs, those with sanitizers and Valgrind
among them, but where a target lacks what a header needs; and the library's
analyzers read each header: MISRA C:2012's addon, CERT C's checks, the three
compilers' and CodeQL ("The other builds", above).

### integrations/ (tested, not proved)

`integrations/autosar/canon_autosar.h` and
`integrations/threadx/canon_threadx.h` include AUTOSAR's and ThreadX's headers,
which are not here. The first is tested against stand-ins for them
(`docs/autosar-classic.md`), the second against ThreadX itself (`20 · ThreadX`,
`docs/threadx/README.md`).
