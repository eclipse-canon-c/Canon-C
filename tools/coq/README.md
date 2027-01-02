# tools/coq: the goals of masks and shifts, proved in Coq

Twenty-two goals, twelve of `bits.h` and ten of `ptr.h` and `memory.h`, speak of
what a mask or a shift leaves of a number. The automatic provers do not find
them; Coq does, as WP states them.

## bits.h's twelve

The automatic provers (Alt-Ergo, Z3, cvc5) leave twelve of bits.h's goals
unproved at every machine model: `frama-c-bits` proves 745 / 757 at
x86_64. Each goal is argued true in docs/deviations.md. VERIFY-061 proves
them in Coq, as WP states them, at x86_64 and the nine machine models. The
job is `12 · Coq: bits.h` (`.github/workflows/coq.yml`), enforced since
VERIFY-061's phase C: with it, bits.h's goals are proved 757 / 757. The
automatic provers' pins stay as they are, because they say what those
provers prove. The bitset and hashmap jobs pin the same twelve under WP's
Typed+Cast model; these proofs are for the Typed model, so those copies
stay pinned there.

| File | What it is |
|---|---|
| `session/interactive/<goal>.v` | The twelve proofs. Each file is the script WP writes for its goal, byte for byte, with the proof after WP's `intros` line. WP names each file after its goal without the `typed_` prefix. |
| `replay.sh` | The check. It compiles each script as Why3 runs Coq, and checks that the proof rests only on names declared in its own script (`Print Assumptions`). It then runs `frama-c-bits`'s command with Coq added, in WP's batch mode, at x86_64 and the nine machine models of `proofs-machdeps.yml`, each on a copy of the session. Each model must give 100 / 100, every goal of the nine functions that have the twelve, with Coq credited with twelve. |
| `phase_a.sh` | Phase A's tool. It writes the twelve scripts as WP gives them, without proofs, and prints the sources of Why3's Coq library. |

**Versions.** Coq 8.18.0 and Why3 1.7.2's Coq library (opam package
`why3-coq`), the versions in the job. Coq is installed into the Frama-C
switch in that job only.

**What a proof rests on.** Each script holds WP's theory for its goal as
Coq declarations and axioms. Each proof uses those declarations and
nothing else, which `Print Assumptions` shows. Coq's kernel checks the
proof, and popcount's per-byte check also relies on Coq's `vm_compute`.

**How the proofs go.** WP's bit operators are declared, not defined. Ten
of the proofs begin with the same block, which derives from WP's axioms
alone that `land`, `lor`, `lxor`, `lsl`, `lsr`, `to_uint32` and
`to_uint64` are Coq's `Z` operations. Each goal is then proved in Coq's
integers. The record has each argument.

**If bits.h's goals change**, WP writes different scripts. Run
`phase_a.sh` to get the new scripts, then carry each proof over by hand,
after WP's `intros` line. A goal whose statement changed may need its
proof changed too.

**To check the proofs locally**, install Coq 8.18 and why3-coq 1.7.2 with
opam. Compile a copy outside the repository, so that Coq's output files stay
out of it:

    cp tools/coq/session/interactive/<goal>.v /tmp/
    (cd /tmp && coqc -R "$(why3 --print-libdir)/coq" Why3 <goal>.v)

`tools/coq/replay.sh OUTDIR` does the same for all twelve, writing in
OUTDIR, and then runs WP at the ten models; that part needs the CI job's
Frama-C setup.

## The ten of the alignments

`core/primitives/ptr.h` rounds sizes with masks, `n & ~(align - 1)` and the like.
Its contracts say what comes of it: a multiple of `align`, and which one. That
holds for a power of two, and no prover finds it for an `align` that is any of
them. `core/memory.h`'s `mem_get_alignment` says that the lowest bit of an address,
alone, is a power of two. Ten goals, in five functions: every other goal that
speaks of an alignment follows from their contracts, in the arena and in the pool
too.

`masks.py` gives them to Coq at x86_64 and the nine machine models, since
VERIFY-440 (VERIFY-438 measured it). It keeps the proofs alone: WP writes each
script's theory and its goal anew and leaves the proof that it finds there
(`-wp-interactive update`). A proof speaks of no name of WP's goal, no order of a
sum and no width, so that one is for a `usize` of 32 bits and of 64. The job fails
unless Coq takes each script as WP left it, each resting on what the script
declares, and WP proves every goal of the five functions. Its log has the goals.

    python3 tools/coq/masks.py OUTDIR

needs the CI job's Frama-C setup with Coq in it.

## Fourteen more, in units of `data/` and in families of `7`

    python3 tools/coq/masks.py OUTDIR more

gives Coq what other jobs leave of masks, shifts, casts and copies (VERIFY-444;
VERIFY-442 measured them): that no bit is set past the end of a bitset's last word,
five goals; the slot that a hash names in the hash map, two; a bound in
`util/random.h`, two, and in `util/crc.h`, one; and at the Cortex-M4 alone, that
`algo_filter`, `algo_unique` and `algo_reverse` find the bytes that `mem_copy` and
`mem_swap` wrote, four. Five of these, and the four, are of WP's memory too: a word
of the bitset is none of its fields, and a cell that is written holds what was
written. It prints what WP gives for each, with the theory of its memory. The job
`coq-more` fails unless Coq takes each script and WP counts its goal proved.

WP gives a script only the theories that its goal uses. The four of `algo/` use no
bits, so that their proof cannot begin with what the others derive of them.

## Which bit a search finds, and how many are set, measured

    python3 tools/coq/exact.py OUTDIR

makes a copy whose `bits.h` and `bitset.h` say which bit each search finds, and that
none lies before it, or behind; that a count is the number of bits that are set; and
that a bitset has no more of them than its capacity
(`tools/probes/change/bitset-loops.diff`, VERIFY-452). Each step of `bits.h`'s two
searches is a loop there, which runs once at the most and says what it keeps. The tool
asks WP what the provers leave, and gives Coq a proof for each goal by its name, made
of the pieces in `proofs/`: a number under a mask; what a loop of the search for the
lowest bit keeps, or for the highest; that no bit is set from a bitset's capacity on,
which `data/bitset.h` leaves to a proof by hand since VERIFY-020; a number as the list
of its digits, which the count adds two by two; and one bit more of a set, for four
inductions. The job `coq-exact` fails nothing: the contracts are not in the headers yet.

VERIFY-446 had another form: a contract for each step, and a count as a recursion. WP 29
takes no contract of a statement, and asks each clause of a search on each of the 64
paths through its six `if`s.
