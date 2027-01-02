# tools/coq: what the automatic provers leave, proved in Coq

WP's three provers (Alt-Ergo, Z3 and cvc5) do not find what a mask or a shift leaves
of a number, nor how many bits of it are set, nor what needs an induction. Coq does,
as WP states it: 52 goals, in four jobs of `12 · Coq: bits.h and the alignments`
(`.github/workflows/coq.yml`). A job fails unless Coq takes each of its proofs.

| Job | Tool | Goals | Machine models |
|---|---|---|---|
| `coq-bits` (VERIFY-061) | `replay.sh` | 11 of `bits.h`: masks, shifts, swaps of bytes, the next power of two | x86_64 and nine more |
| `coq-masks` (VERIFY-440) | `masks.py` | 10 of `ptr.h` and `memory.h`: alignments | the same ten |
| `coq-more` (VERIFY-444) | `masks.py OUTDIR more` | 14 of the bitset, the hash map, `random.h`, `crc.h` and three functions of `algo/` | x86_64, the Cortex-M4 or the MSP430, where a job leaves them |
| `coq-exact` (VERIFY-455) | `exact.py` | 17: 8 of `bits.h`, 9 of the bitset: which bit a search finds, and how many are set | the ten for `bits.h`; x86_64 and the Cortex-M4 for the bitset |

The pins of the proof jobs stay as they are: they say what the automatic provers prove.

**Versions.** Coq 8.18.0 and Why3 1.7.2's Coq library (opam package `why3-coq`),
installed into the Frama-C switch in these jobs only.

**What a proof rests on.** Each script holds WP's theory for its goal as Coq
declarations and axioms: its integers, its bit operations, its memory. Each proof uses
those and nothing else, which `Print Assumptions` shows. Coq's kernel checks the proof.

**How the proofs go.** WP's bit operators are declared, not defined. Nearly every
proof begins with the same block, which derives from WP's axioms alone that `land`,
`lor`, `lxor`, `lsl`, `lsr`, `to_uint32` and `to_uint64` are Coq's `Z` operations. Each
goal is then proved in Coq's integers. The records have the arguments.

## Eleven of `bits.h`: whole scripts

| File | What it is |
|---|---|
| `session/interactive/<goal>.v` | The eleven proofs. Each file is the script WP writes for its goal, byte for byte, with the proof after WP's `intros` line. WP names each file after its goal without the `typed_` prefix. |
| `replay.sh` | The check. It compiles each script as Why3 runs Coq, and checks that the proof rests only on names declared in its own script. It then runs `frama-c-bits`'s command with Coq added, in WP's batch mode, at x86_64 and the nine machine models of `proofs-machdeps.yml`, each on a copy of the session. At each model WP must prove every goal of the eight functions, and credit Coq with eleven. |
| `phase_a.sh` | Phase A's tool. It writes the scripts as WP gives them, without proofs, and prints the sources of Why3's Coq library. |

**If one of these goals changes**, WP writes a different script. Run `phase_a.sh` to
get it, then carry the proof over by hand, after WP's `intros` line. A goal whose
statement changed may need its proof changed too.

**To check the proofs locally**, install Coq 8.18 and why3-coq 1.7.2 with opam.
Compile a copy outside the repository, so that Coq's output files stay out of it:

    cp tools/coq/session/interactive/<goal>.v /tmp/
    (cd /tmp && coqc -R "$(why3 --print-libdir)/coq" Why3 <goal>.v)

`tools/coq/replay.sh OUTDIR` does the same for all of them, writing in OUTDIR, and
then runs WP at the ten models; that part needs the CI job's Frama-C setup.

## The ten of the alignments: proofs alone

`core/primitives/ptr.h` rounds sizes with masks, `n & ~(align - 1)` and the like.
Its contracts say what comes of it: a multiple of `align`, and which one. That
holds for a power of two, and no prover finds it for an `align` that is any of
them. `core/memory.h`'s `mem_get_alignment` says that the lowest bit of an address,
alone, is a power of two. Ten goals, in five functions: every other goal that
speaks of an alignment follows from their contracts, in the arena and in the pool
too.

`masks.py` keeps the proofs alone: WP writes each script's theory and its goal anew
and leaves the proof that it finds there (`-wp-interactive update`). A proof speaks of
no name of WP's goal, no order of a sum and no width, so that one is for a `usize` of
32 bits and of 64. The job fails unless Coq takes each script as WP left it, each
resting on what the script declares, and WP proves every goal of the five functions.
Its log has the goals.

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

## Which bit a search finds, and how many are set

    python3 tools/coq/exact.py OUTDIR

`bits.h` says which bit each of its four searches finds, and that none lies before it,
or behind, and how many bits of a value are set; `data/bitset.h` says the same of a set,
and that it has no more bits set than its capacity (VERIFY-455). The provers find what follows
from that. What it rests on is left to Coq, a proof for each goal by its name, made of
the pieces in `proofs/`:

| Pieces | What they prove |
|---|---|
| `bits_under_masks.v`, `passed_low.v`, `passed_high.v` | what a loop of a search keeps: that the bits it has passed are clear, and that it still holds the rest, by 16 bits, by 4 and by one |
| `digits.v`, `digits_added.v`, `popcount_steps.v`, `popcount_sum.v`, `popcount_bound.v` | that `bits_popcount`, which adds the bits of 64 in pairs, and the pairs in pairs, has their number: a number as the list of its digits, in base 4, 16 and 256 |
| `padding.v` | that no bit of a bitset is set from its capacity on, where `bitset_pad` says it of the last word |
| `words_zero.v`, `words_ones.v` | that no bit is set from the capacity on in a set whose last word is 0, and that each bit is set where every word is all ones: `bitset_init`, `bitset_clear_all` and `bitset_set_all` (VERIFY-457) |
| `set_ones.v`, `ones_of_word.v`, `ones_above.v`, `ones_most.v`, `ones_all.v` | one bit more of a set, and four inductions with it: a word's bits; what lies above the capacity; no more than the capacity; all of them |

The job `coq-exact` fails unless WP proves every goal of the nine functions that have
these, and Coq takes each script. VERIFY-446 and VERIFY-452 measured two forms of the
searches before, with six steps each. WP takes no contract of a single statement, and asks
each clause on each of the 64 paths through six `if`s; what a loop keeps it asks once.
