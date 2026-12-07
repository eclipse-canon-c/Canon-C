# VERIFY-199's probe: the two goals Cortex-M4 leaves that x86_64 proves

At Cortex-M4 (`10 · Machine models` #17, VERIFY-198), the sixteen units of
`semantics/` and `data/` prove every goal their x86_64 jobs prove but two:

    typed_cast_bitset_mask_of_ensures_2
    typed_cast_vec_int_extend_from_range_loop_invariant_5_preserved_part3

At x86_64 each rests on one prover alone, as `13 · Prover agreement` pins
them (`tools/agreement/pins/`): Z3 proves `bitset_mask_of`'s
`\result != 0`, and Alt-Ergo parts 3 and 4 of the preservation of
`vec_int_extend_from_range`'s loop invariant 5. At Cortex-M4 that prover
runs out of WP's 120 seconds. The code is right in both: the mask is
`1 << (i % 64)` in a `u64`, and the range is the function's own copy,
which the vector's stores cannot reach. In the range's goal the model
matters: `isize` is `int` at Cortex-M4, so WP's typed memory keeps the
range's fields with the vector's `int` items, and a store to an item must
be shown to leave the range's step alone; at x86_64 `isize` is `long`,
kept apart. In the mask's, the shift count is `unsigned int` at Cortex-M4
and `unsigned long` at x86_64; why that costs Z3 the proof is not read.

| part | version | what |
|------|---------|------|
| mask | `C` | the tree as committed |
| mask | `L` | a lemma before the function, `bitset_mask_nonzero`: `\forall integer k; 0 <= k < 64 ==> (u64)((u64)1 << k) != 0` |
| mask | `U` | the shift count converted to `u64`, as `size_t` is at x86_64: a code change, as a diagnostic, not a repair |
| range | `C` | the tree as committed |
| range | `P` | loop invariant 5 stated with the step at the entry, `\at(r.step, Pre)`, where it reads `r.step` |
| range | `F` | after the assertion `kept`, an assertion that the store leaves the step: `range_kept: r.step == \at(r.step, LoopCurrent)` |
| mask | `W` | run 2: the shift count computed in 64 bits, `(u64)i % BITSET_BITS_PER_WORD`, so that Cortex-M4's goal is x86_64's but for `i`'s bound: a code change; at x86_64 the cast is the identity |
| range | `A` | run 2: `P`, and after `kept` an assertion stating the new item by the entry's values, `stored: v->items[v->len + i] == \at(r.current, Pre) + i * \at(r.step, Pre)` |

WP runs as the unit's job runs it: Typed+Cast, `-wp-rte`, `-wp-split`,
120 s, the unit's preprocessing (under `-CC` for the range). On the
function alone (`-wp-fct`); the range's on its invariants, assertions
and postconditions (`-wp-prop=@invariant,@assert,@ensures`), what its
versions can change, and a run whose `-wp-prop` gives an error, no summary
or no goal runs again on every goal of the function. At x86_64,
Frama-C's default, and at Cortex-M4 as `10`'s `wp-cortex-m4` jobs run it
(`tools/machdeps/machdep_cortex_m4.yaml`, `-enums gcc-short-enums`).

**The read.** `C` runs first at each model with the three provers
together, `-wp-print` and `-wp-out`: the log gets the function's printed
goals (the mask's; the range's goals share one line, the macro's, so its
titles do not tell them apart), the files WP wrote for the target goals,
and the differences between the two models' files.

**Each prover alone.** Then each version runs three times at each model,
each prover alone, as `13 · Prover agreement` runs a unit
(`tools/agreement/agreement.py`); in `L`, the lemma alone too
(`-wp-prop=bitset_mask_nonzero`, without `-wp-fct`, which may leave it
out). Its goals are sorted as the agreement sorts them: proved by WP with
no prover, by all three provers, by two, by one or by none, with the
proofs over 30 s; each version's against `C`'s at the same model, and each
version's two models against each other.

A copy is of what the unit reads, `core/`, `semantics/`, `data/` and the
driver, under `m4gap_out/<part>/<version>/tree`, and WP runs from its root
with `C`'s arguments, because Frama-C's preprocessing puts its own `-I .`
first (VERIFY-184). Each run is stopped after 60 minutes.

**The file `steps`** says whether it runs (`run`), and which versions
besides `C` (every version where it names none). When it does not say run,
each job skips Frama-C's setup and posts that it did not run.

**Output.** Notices, cut: for each part, `C`'s read at both models (its
summary, the goals not proved, the targets' verdicts, the printed target
goal, the lines in which the two models' files differ); and one for each
version, its goals' classes at each model, the targets' among them, the
goals new or of another class against `C`, and the goals whose class
differs between the two models. Report-only: it scores nothing, and fails
only if a run gives no summary or no per-goal report, or is stopped at its
limit, or a copy cannot be made; the lemma's run alone, which may select
no goal, is reported and not failed when WP exits 0 without a summary. Its
artifacts, `m4gap-probe-mask` and `m4gap-probe-range`, hold each run's
files but the copies.

    python3 tools/probes/verify-199/m4gap_probe.py named
    python3 tools/probes/verify-199/m4gap_probe.py run mask
    python3 tools/probes/verify-199/m4gap_probe.py run range

**Runs.** Run 1, VERIFY-199: `run`, every version then, `C`, `L`, `U`,
`P` and `F`. The read: at Cortex-M4 the mask's count is `to_uint32(i %
64)`, reduced modulo 2^32, where x86_64's is `to_uint64(i % 64)`, and Z3
fails on it, out of memory; the range's fields share the items' memory.
No prover proves the lemma, and neither `P` nor `F` proves the range's
part 3 at Cortex-M4. Run 2, VERIFY-200: `run W A`, `C` and the two new
versions. `W` has Z3 prove the mask's goal at Cortex-M4 as at x86_64, and
leaves the machine code as it is; `A` proves its assertion and not part 3.
**Closed** by VERIFY-201, which puts `W` in `data/bitset.h`: the range's
goal stays unproved at Cortex-M4 alone, argued, as the author chose.
`steps` names nothing; since `W` is in the tree, the mask's `L`, `U` and
`W` no longer apply to it. The predictions and their scores are in
`docs/deviations.md`.
