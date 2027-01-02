# Eva on programs that use Canon-C (VERIFY-066)

To run Eva on your own program, see `docs/using-eva.md`.

WP proves each of Canon-C's functions against its contract: given its
preconditions, the function has no runtime error and ensures its
postconditions. Whether a program that calls the library meets those
preconditions is the program's question, and WP answers it only for code it
is run on. Eva, Frama-C's abstract interpreter, answers it for a whole
program, from `main`: it computes the values the program can take, and
reports each place where a runtime error may happen (an alarm) and each call
whose precondition may not hold.

`programs/` holds one small program per verified unit, 30 in all: one for
each unit of `tools/agreement/agreement.py`; `algo.c`, for `algo/`'s
twenty-one functions; and `util.c`, for `util/`'s headers but `file.h`. The
contracts of these two `7 · Proofs: -CC` proves (`OWN_UNITS` in `eva.py`,
VERIFY-372, VERIFY-391). Each:

- includes its unit's file, and is preprocessed with the unit's own flags,
  so that Eva reads the code and the contracts WP proves (a program for a
  generic container includes the driver its proof instantiates, such as
  `vmacros/vdrivers/vec_verify.h` for `vec_int`; the hash map's makes the
  same instance itself, with a hash function that runs, for its proof has one
  without a body, `OWN_INSTANCES` in `eva.py`, VERIFY-414; and the priority
  queue's includes the header, for the same reason, VERIFY-427);
- calls the unit's functions as a user would, with values the contracts
  allow, and with the values the functions are written to refuse (a full
  container, an index out of range, an overflow);
- checks what each call returns (`CHECK`) and marks its end (`END`), as
  `programs/eva_program.h` says.

`compare_order.c`, VERIFY-084's, is the program of the driver
`vmacros/vdrivers/compare_order_verify.h`, whose functions call compare.h's
comparators and assert that each is reflexive, antisymmetric and
transitive. It runs each function on every value, pair and triple of a few
values of its type (an integer type's bounds, 0, 1 and -1; for `f32` and
`f64` a NaN, the infinities, -1, -0, +0 and 1), the comparators called,
not inlined as in the proof: so Eva checks the 96 assertions at those
values, and E-ACSL as the program runs. Its functions return nothing, and
the assertions are its checks.

`eva.py` runs them in `14 · Eva: programs that use Canon-C`
(`.github/workflows/eva.yml`):

- **Natively.** Each program is compiled with GCC (`-std=c11 -Wall -Wextra
  -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer) and run. It must
  return 0: every check holds when the program runs.
- **Under Eva**, at ten of the machine models the proofs use: x86_64, and the
  nine of `proofs-machdeps.yml` (Cortex-M4, RV32 and RV64 bare metal, 32-bit
  Arm, RV64 and AArch64 Linux, big-endian 32-bit PowerPC Linux, and
  Frama-C's own `ppc_32` and `msvc_x86_64`). For each program and model it
  reports:
  - whether the analysis reached the end of `main`, and the values Eva
    computed for the count of failed checks there (`{0}`: Eva found every
    check to hold);
  - the alarms;
  - the calls whose precondition Eva found invalid or could not decide,
    those the program makes and those the library's own code makes;
  - the program's checks Eva could not confirm, by line.

Eva is told three things beyond the defaults (`eva.py`, with the reasons):
`-eva-precision 3 -eva-split-return full` for every program;
`-eva-use-spec ptr_align_padding` for a program that includes
`core/primitives/ptr.h`, since Eva cannot compute an address modulo an
alignment (it does not know where an object lies in memory) and the
function's contract, which WP proves, bounds the result; and
`-warn-special-float none` for `compare.c`, which sorts a NaN.

What it shows, and what it does not:

- An alarm or a precondition Eva cannot decide is not a bug found: Eva
  over-approximates, and a property it cannot decide may hold. Each one is
  read, and is either fixed or argued.
- A precondition Eva finds invalid is broken on every path Eva considered
  to reach the call: a bug in the program, in the contract, or in Eva's
  reading of it.
- No alarm and every call valid holds for these programs, at these models,
  under Eva's assumptions (its machine model and Frama-C's specifications of
  the C library), not for every program that uses Canon-C.

## Pins

`pins/MODEL.txt` keeps, for each program, what Eva gives at that model: the
program's line, without the time, then each property Eva leaves open, as
`eva.py` prints them (VERIFY-066 run 2). `eva.py run` compares each program
with its block and says "as pinned", "not as pinned" (with the difference)
or "no pin". A new program is measured first: its block is the line "PROGRAM @
MODEL: measured VERIFY-NNN", and what Eva gives is reported and not held
(as `util.c`'s was, from VERIFY-391 to VERIFY-398), nor asked for by `mdr.py`
below, where a run that stops has no SARIF (VERIFY-393). A run that stops says
why, in Frama-C's own words. A pin changes only with a record that says why; `eva.py pin
DIR` writes the files from a run's summaries.

Open at x86_64: 8 alarms; seventeen of Canon-C's own assertions; 66 calls the
programs make, and 32 the library makes, whose precondition Eva cannot
decide; 44 checks it cannot confirm. None is invalid. The other nine models leave the same open, but for
`borrow.c`'s four calls, open at x86_64 only, and `ptr.c`'s two
preconditions, whose text names the model's largest `usize`. Each holds,
for the reason given below.

Two limits of Eva's account for most of them. Its domains keep a range for
each value, and do not relate one value to another: Eva cannot confirm
`mark <= arena->offset` when both are ranges, nor a property of every
element of an array. And it does not know where an object lies in memory,
so an address converted to an integer is unknown to it; `arena_alloc` pads
each allocation from the address it starts at, so an arena's offsets, and
the pointers made from them, are ranges.

### Calls the programs make

| program | calls (x86_64) | why the precondition holds |
|---------|----------------|----------------------------|
| `pool.c` | 24: `pool_invariant`, or `pool_invariant_read`, at every call after `pool_init` | `pool_init` ensures `pool_invariant` when it succeeds, which the check at line 19 confirms; each allocation and reset ensures it again, and every query assigns nothing. Part 4 of `pool_init`'s postcondition is a residual WP leaves, argued in VERIFY-010's Category 2a (`docs/verification.md`). |
| `hashmap.c` | 16: `hashmap_inv_`, or `hashmap_inv_read_`, after the first insertion | `hashmap_init` ensures it when it succeeds, and the program returns otherwise; `insert`, `remove` and `clear` ensure it; the queries and `iter_next` assign nothing of the map. The program's write at line 36 goes through `get_or_null`'s result, which points at a slot's `value`, a field the invariant does not mention. |
| `stringbuf.c` | 11: `stringbuf_ok`, or `stringbuf_wf`, after `stringbuf_append_fmt` (line 26), and on the arena-backed buffer | `stringbuf_init_buffer` and `stringbuf_init_arena` ensure `stringbuf_wf`; each append ensures it when it succeeds, and `stringbuf_unchanged`, which keeps it, when it fails; `stringbuf_truncate` and `stringbuf_clear` ensure it; the queries assign nothing. Eva reads `vsnprintf` by its specification, which does not give the bytes it writes, so it does not see the terminator `stringbuf_wf` asks for. |
| `vec_fmt.c` | 3: `stringbuf_ok`, or its read form, at lines 14, 29 and 30 | `vec_int_to_stringbuf` ensures `stringbuf_wf` when it formats (lines 29 and 30). At line 14, in the callback `hex`: `stringbuf_clear` (line 30) ensures it, and each `stringbuf_append_fmt` the callback makes keeps it; nothing else writes the buffer while `vec_int_to_stringbuf_cb` runs. |
| `diag.c` | 3: `frame_strings_ok` of a frame (line 41), or of every frame (lines 43 and 45) | Each frame's `file` and `func` are the string literals `DIAG_PUSH` and the program pass, and `diag_push` ensures the message it stores is terminated. Its contract states the earlier frames kept whole, each as it was or, when the stack was full, as the next one was (VERIFY-073), but not that their `file` and `func` are still strings after the push, which WP did not prove (VERIFY-073, runs 1 and 1b). Its body keeps them: a push writes the new frame only, and when the stack is full, copies whole frames. Argued from the body (VERIFY-066, run 2). |
| `arena.c` | 1: `mark <= arena->offset`, at line 39 | `arena_mark` ensures its result is the offset (line 37); `arena_alloc` ensures the offset grows by the size when it succeeds and stays when it fails (line 38). |
| `region.c` | 1: `region_end`'s `region_hook_rule`, for each hook | `region_hook_rule` has no definition: its meaning is its comment in `core/region.h`, which no tool reads. The program's two hooks write `order` and `ran` only: they do not end the region, move its storage, or touch its arena or its slots. |
| `ptr.c` | 1: `ptr_align_up`'s `fits`, at line 36 | `odd` is one byte into `words`, 64 bytes long: its address plus 7 is an address inside `words`, so it does not pass the largest `usize`. |
| `borrow.c` | 4, at x86_64 only: `source_live`, `\object_pointer(b->ptr)`, at lines 19 and 22 | The pointers are `&value` and `NULL`, both object pointers. At Frama-C's own `x86_64` and `x86_32` models, Eva does not decide `\object_pointer` of a pointer read from a structure returned by value; the other nine models do, and so does x86_64 for the same pointer read directly (a 15-line program, with Frama-C 25 here). |
| `util.c` | 2: `intern_pool_ok`, at lines 110 and 111 | `intern_pool_init` ensures it when it succeeds, and the program returns otherwise; `intern_string` ensures it, whatever it answers. WP proves both (VERIFY-406). That every slot is reached from the one where its text is looked for first is a property of every element of an array, which Eva's domains do not confirm (above). |

### Calls the library makes

Twenty-three of the 32 are calls inside one of Canon-C's functions, and WP proves
the precondition when it proves that function: in `arena_free_bytes` and
`arena_free_cbytes` (of `bytes_from` and `cbytes_from`); `pool_alloc_zero`,
`pool_try_alloc` and `pool_try_alloc_zero` (of `pool_alloc` and
`pool_alloc_zero`); `pool_reset_secure` (of `pool_reset`);
`hashmap_get`, `hashmap_get_or_null`, `hashmap_insert` and `hashmap_remove` (of
`hashmap_find_`), `hashmap_insert` (two of `hashmap_put_`), `hashmap_remove` (two
of `hashmap_take_`) and `hashmap_contains_key` (of `hashmap_get`), whose order of
the slots Eva's domains do not keep; `stringbuf_append` (of `stringbuf_append_bytes`);
`stringbuf_append_fmt` (of `stringbuf_append_fmt_va`);
`stringbuf_append_fmt_va` (of `vsnprintf`); `vec_int_to_stringbuf` (of
`stringbuf_append_fmt`); `diag_render` (of `snprintf`); `ptr_align_up` (of
`align_up`); `intern_string` (of `intern_slot_`) and `intern_pool_init` (of
`intern_string`). None is among the residuals the proof jobs pin. Each holds when the calling function's own precondition
does, which Eva checks at the program's call: valid, or one of the calls
above. One reads differently in the two tools: WP proves `diag_render`'s
call of `snprintf` against `diag.h`'s own specification of it (VERIFY-017's
trusted stdio axioms), which asks `\valid(buf + (0 .. size - 1))`; Eva reads
Frama-C's, `snprintf_va_2`, whose precondition is that or another
condition.

The other nine are preconditions of two calls that `util.c` leads to: the three
of `str_equal` that `intern_slot_`'s search has, and the six of `memcmp` that
`str_equal` has there. Each asks that a text can be read: one of them the text
that the program passes, a literal, the other a slot's of the pool's table. The
table and its texts lie in the arena, at offsets that Eva keeps as ranges, so a
slot's pointer is, for Eva, any of the bytes there. It is `NULL`, which the
search tells apart, or the copy that `intern_string` made, written whole when it
was stored and there as long as the arena is. CBMC checks both calls for every
pool of a few slots and every text of a few bytes (VERIFY-389).

### Alarms

| program | alarm | why no runtime error happens |
|---------|-------|------------------------------|
| `ptr.c` | 2, at line 38: `\pointer_comparable` of `up`, then of `down`, with `NULL` | `ptr_align_up` and `ptr_align_down` convert an integer to a pointer (`(void *)(uintptr_t)...`), which C leaves implementation-defined (C11 6.3.2.3, paragraph 5). On the flat address spaces Canon-C supports, the address of a byte of an object, converted back, points at that byte, and compares with `NULL` as any pointer does. Eva does not take a pointer made from an integer to point into an object. |
| `vec_fmt.c` | 1, at line 29: `\dangling` of the byte `stringbuf_str(&sb)[0]` | The byte is one `vsnprintf` wrote. Frama-C's specification of `vsnprintf` makes the bytes it writes depend on its `va_list`, which holds addresses of locals that end with the call, so Eva cannot rule out that a byte is such an address. A character written for `%d` is not an address; the program reads `'7'`. |
| `util.c` | 5, `\pointer_comparable`: of a slot's pointer with `NULL`, in `intern_slot_`'s search and in `intern_string` after it; of the two texts that `str_equal` is given there, and of one of them with `NULL`; and of the two that `cstr_equal` is given | The first four are the slot's pointer again (above): it is `NULL` or points at a text in the arena, and C compares two such with `==` whatever they point at (C99 6.5.9, paragraph 6). `cstr_equal` is given two literals. Whether two that are equal are one object C leaves open (C99 6.4.5, paragraph 6), and the answer is the same either way, since the texts are compared next. |

### Assertions

| program | assertion | why it holds |
|---------|-----------|--------------|
| `vec_range.c` | `kept`, in `vec_int_extend_from_range`'s loop (`data/vec/vec_range.h`, VERIFY-079): each slot before the one just stored holds what it held when the iteration began | WP proves it, every part (`frama-c-vec-range`). It is a property of every element of an array, which Eva's domains do not confirm (above). `eva.py` prints it among the alarms; the program's line does not count it, as Eva does not. |
| `bitset.c` | 2: `each`, in `bitset_or` and `bitset_xor` after their loops (`data/bitset.h`, VERIFY-422): which bits are set, from those that both bitsets held before the call | WP proves both (`frama-c-bitset`), from what the loop says of each word. They relate each bit to two others, which Eva's domains do not. |
| `bitset.c` | 13, of the searches and the counts (`data/bitset.h`, VERIFY-455): `place`, `word` and `shifted` in `bitset_find_first`, `bitset_find_next` and `bitset_find_last`, which say that a bit of the set is a bit of a word; `word`, `above` and `most` in `bitset_count`, and `all` in `bitset_is_full`, which say how many bits are set | WP proves the nine of the searches (`frama-c-bitset`), and Coq the four of the counts (`12`, `tools/coq/exact.py`). Each speaks of every bit of a set, or of how many they are, and Eva's domains of neither. |
| `pool.c` | `times`, in `pool_init` (`core/pool.h`, VERIFY-440): so many slots, each of a size that is a multiple of 16, take a multiple of 16 bytes | WP proves it (`frama-c-pool`). It says so of every number of slots, and Eva's domains do not multiply two ranges into a multiple. |

### Checks Eva cannot confirm

Each holds when the program runs (`native`, under AddressSanitizer and
UndefinedBehaviorSanitizer). Eva cannot confirm the 44 because:

| cause | checks |
|-------|--------|
| A result of a C library function Eva reads by its specification, which does not give it: `memcmp`'s; `vsnprintf`'s or `snprintf`'s and the lengths that follow from them; and where `strtod` stopped | `array.c` 29, 31, 33; `memory.c` 26, 27, 41; `slice.c` 22, 26, 52, 53, 55; `stringbuf.c` 26, 27, 28, 29, 34; `vec_fmt.c` 28, 29, 31, 32, 34; `diag.c` 42, 44; `util.c` 47, 76 |
| An address: whether two objects overlap, an address's alignment, a pointer made from an integer, an id mixed with its owner's address (WP proves the id is not 0) | `memory.c` 20, 23; `ptr.c` 38, 39; `lifetime.c` 17 |
| A relation between values Eva keeps as ranges, an arena's offsets | `arena.c` 35, 40, 42, 43, 45, 46; `pool.c` 35; `util.c` 112 |
| Zeros written through a pointer whose offset is a range: Eva keeps the bytes' earlier values among the possible ones. WP leaves the zeroing postconditions too, argued in VERIFY-009's Category 2c (VERIFY-039, G2 and G3) | `arena.c` 27, 29; `pool.c` 26 |
| Two regions exchanged piece by piece, at an offset that is a range: for Eva each byte may be what either held. WP proves `mem_swap`'s contract | `memory.c` 67 |
| Zeros written through a `volatile` pointer, as secure zeroing does so that the compiler keeps the writes: Eva does not keep a value written through `volatile` | `memory.c` 35, 46 |

Enforced since VERIFY-066's third run (`ENFORCE` in `eva.py`): a program
that does not reach its end, or is not as pinned, fails its model's job.

    python3 tools/eva/eva.py list
    python3 tools/eva/eva.py native [PROGRAM...]
    python3 tools/eva/eva.py run MODEL [PROGRAM...]
    python3 tools/eva/eva.py report [DIR]
    python3 tools/eva/eva.py pin DIR [NOTE]
    python3 tools/eva/eva.py check

Frama-C 25 needs `EVA_FRAMAC_ARGS=-c11`, which 29, the CI's, does not.
`8 · Records` runs `eva.py check`: every unit has a program and every program
includes its unit's file; the models are the workflow's, and the proofs'
but LEON3 and TriCore (class ilp32s), which Eva does not run at;
every model has a pin file, with a block for every program.

## Code scanning (VERIFY-082)

MdR, Frama-C's Markdown Report plug-in, writes the statuses of each run as
SARIF too: `eva.py run` has it write `eva_out/MODEL/PROGRAM.sarif`, without
the C library's own properties (`-mdr-no-print-libc`), when the Frama-C has
it (29 does, 25 does not). The `eva total` job reads them with `mdr.py`, which
writes the properties that Eva leaves open as one SARIF run: the alarms, the
assertion, and the calls whose precondition Eva cannot decide.

**What GitHub's code scanning gets** (category `eva`, each time the workflow
runs) is those that no pin holds: a new one, which nobody has explained yet. It
stands on the project's security page until its pin and its reason above are
written, and the run that finds it is red too. While the pins hold, the page is
empty (VERIFY-418, the author's choice of 2026-12-31). Until then it got them
all, 84 at first and 103 at the last, each a warning on that page with its reason
here; the author dismissed the 84 on 2026-12-23. Every one is in
`eva_open.sarif`, which the run keeps for 90 days.

Where a result comes from:

- An alarm comes from MdR's SARIF: its open result at the alarm's file and
  line, under the alarm's name, so MdR and Report's table must agree on it.
- The assertion and the preconditions come from Report's table, which the
  pins are made from, at the region of MdR's result at their place.
  Frama-C 29's MdR gives every ACSL property the kind pass, whatever its
  status, and the level none unless it is invalid: in VERIFY-082's run 1,
  of its 293540 results, the 30 alarms were open and all the others
  passing, none open at a place the pins hold.

Each result has a start line and two columns, as GitHub's smallest example
has: in VERIFY-082's run 2 the 81 results with only a start line made no
alert.

A property open at several models, or reached from several programs, is
one result, which names them. Each is a warning for Unknown, an error for
Invalid; none is invalid. Code scanning does not show a result of level
none. Each result has its own fingerprint, from its rule, file, line's text
and property, so that two properties on one line are two alerts; the
upload warns, for each, that its own fingerprint, from the line alone,
differs, and keeps ours. The reasons above are why each pinned one holds; its
field `pinned` says which are.

MdR's other open results are counted and not uploaded: none so far, as it
leaves only alarms open. So are its results of level error, which it gives
an invalid property; the log lists them by place.

    python3 tools/eva/mdr.py merge [DIR] [OUT]

`eva.sarif` and `eva_open.sarif` are written, and the first uploaded, only when
every program has its SARIF at every model. A program without it, or a pinned
alarm with no open result in MdR's SARIF, fails the total job, and nothing is
uploaded: since VERIFY-082's run 3 (`ENFORCE`); runs 1 and 2 reported.

## E-ACSL (VERIFY-083)

E-ACSL, Frama-C's runtime assertion checker, turns a program's annotations
into C that checks them while the program runs: the contracts of the
functions it calls, their assertions and loop invariants. Where Eva leaves a
call's precondition Unknown for all the values a program could take, E-ACSL
checks it on the values the program does take.

The `e-acsl` job of `14 · Eva` runs `eacsl.py` on the 30 programs, at
x86_64, the host's model. Each is instrumented and compiled by
`e-acsl-gcc.sh` (the segment memory model, `--keep-going`), with Eva's
preprocessing, C11, and Frama-C's C library (`-L`), whose logic Canon-C's
contracts name; `eacsl_markers.c` defines the markers CHECK and END
call under Frama-C. Each then runs without address randomization
(`setarch -R`): the segment model wants the program's memory where it
expects it, and with randomization its runtime stops at the start
("Unsupported TLS area in the middle of heap area").

A program is as E-ACSL runs it when it is instrumented and compiled, and
runs to its END with no CHECK failed, no annotation failed ("FILE:LINE:
Error: KIND failed:", which `--keep-going` reports and goes on) and no
verdict E-ACSL calls unsound. The exit status does not tell a failed
annotation, with `--keep-going`. Counted besides: the annotations E-ACSL
does not translate, by construct (it never checks an `assigns` clause), and
the checks it inserts.

    python3 tools/eva/eacsl.py run [PROGRAM...]

Each program's result is pinned, in `eacsl_pins.txt`: `runs`, as above;
`runs, without: NAMES`, the same where the contracts of these functions are left out
(Frama-C's `-e-acsl-functions`), for E-ACSL cannot translate them, or translates
them wrongly (VERIFY-456); `stops: mkBinOp`, E-ACSL's translation stopping on a C
integer beside a GMP one; `stops: typing`, on a term that it gives no type; or
`stops: does not finish`, E-ACSL's stack overflowing, or 300 s passing. In its
first run 10 of 26 programs ran, 6 stopped on `mkBinOp` and 10 did not finish
(VERIFY-083's run 1c). Today, of the 30 programs, 16 run whole, 8 run without the contracts of 17
functions, and 6 are measured again. Of those 24, 23 ran so in VERIFY-453's push,
with 10618 checks, none failing; the other is the priority queue, predicted to run
since three of its contracts say how an index compares before what it is, the order
that E-ACSL can compile. E-ACSL takes the label `LoopEntry` for the
present, with a warning, and a loop invariant that compares with a value at the
loop's start can then fail where it holds: `core/memory.h`'s loop names a label
of its own, of which E-ACSL says that it leaves the invariant out (VERIFY-436).
Since VERIFY-083's run 2 a result not as pinned fails the job, as does a program
compiled and not as E-ACSL runs it, which is never pinned.

**What did not finish** was one thing (VERIFY-453). For each C value that an
annotation reads, E-ACSL has Frama-C's RTE say what could go wrong, and
translates that too. Of a `_Bool` in a struct RTE says that it is 0 or 1, which
reads the same field again, and so on with no end: `\result <==> o.has_value`
was enough. Frama-C's `-no-warn-invalid-bool` leaves that question out, and
`eacsl.py` gives it. Nothing else is lost: whether a `_Bool` holds 0 or 1 is
Eva's question, at each of the ten models.

**Which contracts E-ACSL must leave out** is what `functions.py` finds, and the
job `e-acsl-functions` reports, for each program that is not pinned to run. It
asks each function alone, one that is only declared too, and then takes the
program without those that stop, without those that E-ACSL does not translate with
the others, without those whose checks do not compile, and without those with a
check that fails as the program runs, until the program runs to its end. The last
kind is to be read one by one, for it may be E-ACSL's translation or the contract.
Three such stand in the pins, and each is the translation: of `array_int_8_get`,
`vec_int_pop` and `stack_int_pop`, `\old(a->items[i])` is read as every call begins,
also one whose index has no element, for which the contract has another behaviour.
The other fourteen stop the translation, or give C that does not compile. WP proves
each contract that is left out.

Five do not run yet, whatever was left out so far: `algo`, which stops on a constant
without a value that, it seems, a function that is only declared names; the hash map
and `util`, which stop on a term with no type though each function passes alone; and
`stringbuf` and `vec_fmt`, whose function with "..." GCC refuses as Frama-C writes it
anew, and where E-ACSL, with the function as it is written, calls its verdicts not
sound, and guesses that each holds.

    python3 tools/eva/functions.py [PROGRAM...]

    python3 tools/eva/eacsl.py pin [DIR] [FILE]
    python3 tools/eva/eacsl.py check

Frama-C 25, here, has E-ACSL but not its script; it instruments 4 of the
26 programs, and stops on the others (VERIFY-083). Through a stand-in for
the script, it runs `compare_order.c`, 313 checks, none failing (VERIFY-084).
