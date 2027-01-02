# What a change does to its proofs, measured before it is made

A change of a contract, or of a function that has one, moves pins that WP
alone can give: how many goals a unit has, which of them are proved, and
which provers prove each. A full run of the proofs takes an hour and a half,
and a change whose pins were guessed wrong fails it. So a change is tried in
a copy first, on the functions it touches, and then made with its pins, as
VERIFY-186 did for VERIFY-187 and VERIFY-354 for VERIFY-356. `probe.py` does
that for any change (VERIFY-360); `9 · Probes`' job `change-probe` runs it.

**A case** is an entry of `cases.json` and a diff beside it:

| in `cases.json` | |
|---|---|
| its name | the diff is `<name>.diff`, or the one that `diff` names, applied with `patch -p1` to a copy of `core/`, `semantics/`, `data/`, `algo/`, `util/` and `vmacros/vdrivers/` |
| `record`, `what` | the record that predicts it, and what it changes, in a line |
| `unit` | a unit of `tools/agreement/agreement.py`, whose command the probe takes: the file, the memory model, the preprocessing |
| `file`, `cpp` | another file or preprocessing in place of the unit's, for functions that no unit holds yet |
| `options` | options of WP's that the copy runs with, beside its diff or, where `diff` is empty, in place of one (VERIFY-387) |
| `machdep` | a machine model of `tools/machdeps/` in place of x86_64 (VERIFY-423) |
| `alone` | `false` where only the three provers together are asked, as a job asks them |
| `base`, `changed` | the functions WP runs on (`-wp-fct`), in the tree and in the copy; `base` is empty where the tree has none of them; `@lemma` in their place: the lemmas that the file holds; or lemmas by name, `@` before each |

**`steps`** names the cases to run, or `none`; with `alone`, each side runs
three times more, each prover alone, as the prover agreement runs a unit,
whose pins need it. A push that changes the probe starts it, each case in a
job of its own, at the same time as the others.

**What it gives.** For each case a notice: the functions' goals before and
after, how many are new, gone and of another class, and those not proved.
The difference is what the change adds to each unit that holds the
functions: a unit proves again the functions of every header it includes. A
second notice names the goals one or two provers prove. The log has all of
it by name, and the text WP prints of each goal not proved.

    python3 tools/probes/change/probe.py check   the cases, and that the diffs named apply
    python3 tools/probes/change/probe.py run     in CI: it needs Frama-C with WP

**Runs.** Run 1, VERIFY-360: `pool_init`'s "untouched on failure" as a
clause, in two forms ('76); contracts for vec's three views on `slice.h`'s
types ('72); for the 17 typed functions of `DEFINE_PRIORITY_QUEUE` ('73);
and the exact result of `compare.h`'s 24 comparators in their contracts, on
the 24 and on the queue's call to them ('74).

Run 3, VERIFY-387: `region_end`'s loop, whose variant WP proves for every
call, though the function claims to end only where it calls no hook. With
`-wp-variant-with-terminates` WP proves it for the calls that the claim is of.
The other two functions of the unit that have a loop are measured with it.

With it, VERIFY-392: the seven comparisons of `slice.h` and `memory.h`, each
contract with what its answer means, that the bytes are the same; and the four
appends of `stringbuf.h` that take a text, each with the characters it added.

Run 4, VERIFY-397: `checked.h`'s five functions at `i64`, 189 goals; and the
three at `isize` with their portable code in the same form, with them
`checked_add` and `checked_add_u64`, whose two goals that WP leaves go with one
line of each: 187 goals of the five in place of 1363, each proved. And
`slice.h`'s five functions of a read-only byte view, with how much `bytes_take`
and `str_take` take; that the length `str_from_cstr` finds is `strlen`'s; and
what `borrowed_str_eq` compares.

Run 5, VERIFY-401: the string pool of `util/str/intern.h`, whose two functions
had no contract. `intern_string` in three parts, the search for a text's slot,
its copy, and the two put together, each with its contract; `intern_pool_init`'s;
the lemmas that lead to them, and the one axiom among them, proved by a loop.

Run 6, VERIFY-405: what a call that is refused leaves, said as a result, which
WP takes from a called function, where the contracts say it as the frame of one
case, which it does not take. The functions of eight headers that can refuse, in
nine cases; and five callers that go on after a refused call, with the contracts
as they are and with the change. And one of VERIFY-404's: checked_mod_i64 as
MicroBlaze compiles it, whose flag is all that is changed.

Run 7, VERIFY-408: what a caller asks of a call, and the contracts did not say.
Eighteen small callers, each of one thing that a reader takes for granted, with
the contracts as they are and with the change; and the functions whose contracts
say more with it, in fifteen cases: which bytes and bits a call leaves, where a
block lies and that it may be written, and the queue's functions, which had no
contract.

With it, VERIFY-410: the order of the hash map's slots, of which no contract
spoke, and what rests on it: that `get` finds what `insert` stored. The map's
code with one search, one way in and one way out, each with its contract; the
map's functions over them; the lemmas and the facts that lead there; and six
callers.

Run 8, VERIFY-417: which bits `bitset_and`, `bitset_or` and `bitset_xor` leave.
VERIFY-408 asked for it and two parts of each clause found no prover; the clauses
speak now of what the other bitset held before the call, and the code has the
steps that lead there. A caller of `bitset_or` goes by the clause.

Run 9, VERIFY-420: the priority queue's order, which its header said could not be
stated, for a queue of any size, elements of any size and any comparator that
writes nothing. Each function in one of seven cases, and the queue as it is in
one; the lemmas; two facts that need an induction, by loops; three callers; the
typed functions; and the lemmas of the sorts, whose predicates on values and
counts move to `compare.h`, where the queue can read them. And `heap-count`, the
first case that proves nothing and counts: how many goals each proof job has that
reads what the change touches, in the tree and with the change (`count.py`).

Run 10, VERIFY-423: the queue's cases again, for there are two lemmas more, and
at the Cortex-M4 too, the first cases at a machine model; and four of
`vec_extend_from_range`'s loop, whose invariant one prover finds at the Cortex-M4
in 75 to more than 120 seconds. In each run's log a proof that takes the three
provers together over 30 seconds is named with its time.

Run 11, VERIFY-424: the queue's cases again. It keeps the swap it has, which
makes the same machine code as before, where runs 9 and 10 had a loop over
pieces; and the lemma that CI's provers left in run 10 has two more before it.
`heap-smoke` asks for the smoke tests that `16` will run on it.
And three of the swap in `algo/`'s sorts and in `algo_reverse`, which become the
queue's, for reverse in a function of its own.

Run 12, VERIFY-426: the two changes to come, in one diff. `mem_swap` takes two
regions of any size, so that the sorts, `algo_reverse` and the priority queue have
no loop of their own for a large element; two forms of the sorts, with a name of
their own for the swap and without. And the queue's unit whole: three cases run
its 157 functions of other headers beside its lemmas, since WP gives each lemma
of a file to every goal of it: in VERIFY-414 the hash map's cost a goal of
`bits.h` its only prover.

Run 13, VERIFY-432: what `docs/verification.md` says that contracts do not say,
where WP can prove it: which slot `pool_get_const` gives and what the pool's views
hold, where an arena's free bytes start, what a cut of a borrowed string is, what
`ptr_is_aligned` answers, and the two distances of `ptr.h`, whose contracts took no
pointer one past the end, which their comments allow. And a vector without a
buffer cut at 0, which added 0 to NULL (VERIFY-018, F2). Four callers go by them,
each of which today's contracts leave without a proof.

Run 14, VERIFY-438: `ptr.h`'s alignment functions say what they give as a formula
of masks, which no prover relates to multiples. The change says it in multiples,
so that a caller can use it, `mem_align` and the arena's two allocations first; and
only three functions speak of a mask still. Their six goals, and two of
`mem_get_alignment`'s, `12` gives to Coq (`tools/coq/masks.py`). `masks_false.h`
states seven false things of masks and rests, each with its counterexample: a
prover that proves one cannot be believed on the others. And the twenty goals that
`7` leaves at the Cortex-M4 alone (VERIFY-437) are asked of each prover by itself,
for 400 seconds, or 200 for the loop's sixteen, with the text of those that stay.

Run 15, VERIFY-442: `bitset_find_next` says what it gives from the capacity on, and
its loop where it begins, the two clauses that VERIFY-039 named for the two goals
that the bitset's unit leaves of it. And the loop that fills a vector of structs,
of which the Cortex-M4 leaves sixteen goals: a struct's field of 32 bits and the
vector's length are of one type there, so that WP keeps them in one memory, and a
slot that is written could be the length. Two forms say that it is not.

Run 16, VERIFY-446: which bit the searches find, and how many bits are set. `bits.h`
said how large the result of its four searches, and of its count, can be, and no more,
and the bitset's functions no more for that. With `bitset-exact.diff` they say which
bit it is, and that none lies before it, or behind, and that a count is the number of
bits that are set. The steps of the two searches, the count and four facts of the
bitset's are for Coq (`tools/coq/exact.py`), and are the goals that these cases leave. And the loop that fills a vector of structs, a third time: run
15's second form left four of its sixteen goals, each asked of the vector as the loop
leaves it; this form speaks of the vector as it came.

Run 17, VERIFY-452: the searches and the counts again. Run 16 had a contract for each
step of `bits.h`'s two searches, which WP 29 passes over: each clause of a search was
asked on each of the 64 paths through its six `if`s, and WP was stopped after 60
minutes. With `bits-loops.diff` each step is a loop, which runs once at the most and
says what it keeps, so that no path goes through two of them. And a count is a sum of
64 terms, written out, where it was a recursion, which E-ACSL cannot translate: so
E-ACSL can check it as the program runs. The bitset's functions proved what run 16
asked of them, from `bits.h`'s contracts; `bitset-loops.diff` has the same and one
clause more, that a bitset has no more bits set than its capacity. VERIFY-455 makes
them in the two headers, with three of the six loops of each search, by 16 bits, by 4
and by one: each keeps what it kept here, word for word.
