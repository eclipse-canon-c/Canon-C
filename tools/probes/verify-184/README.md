# VERIFY-184's probe: hashmap's four frame goals, as WP states them

`frama-c-hashmap` pins four goals that no prover proves, all of them parts
of the frame of `hashmap_insert` or `hashmap_remove`, `assigns map->len,
map->slots[0 .. map->capacity - 1]`:

    typed_cast_hashmap_insert_assigns_exit_part10
    typed_cast_hashmap_insert_assigns_normal_part18
    typed_cast_hashmap_remove_assigns_exit_part12
    typed_cast_hashmap_remove_assigns_normal_part022

The job's log names them; it prints no goal's text. VERIFY-175 placed
them, from WP's source, as the check of a loop's `loop assigns` against the
function's frame, on the normal exit and on an exit through a call:
insert's probe loop and remove's shift loop, the two loops whose `loop
assigns` names the slots through `map->capacity`, a field of the map. This
probe prints the four as WP states them, and tries repairs in copies.

**What run 1 read** (VERIFY-184). Each of the four asks `(x <= x_2) \/
included(a, x_1, a_2, 1)`: that the loop's slots, `5 * x` cells, lie in the
frame's. The loop's count `x` is `map->capacity` as the memory after the
loop's havoc holds it, and that memory is defined by a havoc over the
region `x` counts; the frame's count is read at the entry. WP assumes the
loop's invariants in this goal at the loop's entry only, so an invariant
that keeps `map->capacity` changes nothing (run `A`).

| run | what |
|-----|------|
| `C` | the tree as committed |
| `A` | a copy in which each of the two loops states too that `map->capacity` and `map->slots` keep their values at the function's entry (`loop invariant map->capacity == \at(map->capacity, Pre);` and the same of `map->slots`) |
| `B` | a copy in which each of the two loops counts its frame at the function's entry: `map->slots[0 .. \at(map->capacity, Pre) - 1]` |
| `BA` | a copy with both |
| `N` | a copy with the `hashmap_insert` of `insert.diff`: at the load limit it gives a key the map has the new value, and refuses a new key alone (VERIFY-354) |

A copy is of what the unit reads, `core/`, `semantics/`, `data/` and the
driver. WP runs as the unit's job runs it: Typed+Cast, `-wp-rte`,
`-wp-split`, Alt-Ergo, Z3 and CVC5 at 120 s, the unit's preprocessing under
`-CC`; on the two functions alone (`-wp-fct`), with `-wp-print`. A copy
runs from its root with `C`'s arguments, because Frama-C's preprocessing
puts its own `-I .` before the arguments it is given (its manual: the
default command is `gcc -C -E -I .`), so an `-I` to a copy would lose to
the tree's own `data/`. A run is stopped after 60 minutes.

**What run 2 found** (VERIFY-185). `B` proves every goal of the two
functions, 823 of 823, the four by Qed alone; so does `BA`, 849 of 849.

**The file `steps`** says whether it runs (`run`), which runs (`C`, `A`,
`B`, `BA`, `N`; `C` and `A` where it names none), and on what: with `every`,
every goal of the two functions; without it, the frames
(`-wp-prop=@assigns`), with the loop invariants in `A` and `BA`
(`-wp-prop=@assigns,@invariant`), and a run whose `-wp-prop` gives an
error, no summary or no goal runs again on every goal. With `alone`, each
run runs three times instead, each prover alone and without `-wp-print`,
as `13 · Prover agreement` runs a unit, and its goals are sorted as the
agreement sorts them: proved by WP with no prover, by all three provers, by
two, by one or by none, with the proofs over 30 s; each later run's classes
are set against the first run's. When it does not say run, the job skips
Frama-C's setup and posts that it did not run.

**Names.** WP 29 prints a goal's title, `Assigns (file ..., line ...) in
'f' (k/n)`, not its name, which only the per-goal report
(`-wp-report-json`) gives. A printed frame goal is paired with part `k` of
the frame goal of `f`, normal or exit, whose parts in the report number
`n`; where both number `n`, by the order of the two lists, if that order
agrees with every other pairing. Where WP prints a goal's provers, their
result is checked against its name's verdict; for one of the four not
paired, or paired against that check, every printed frame goal with its
part number is shown.

**Output.** The log has each run's summary, the goals of the two functions
not proved, each function's printed frame goals with their names, the full
text of the goals paired with the four and of every printed goal no prover
proves, and in a copy the goals of the lines it adds or changes. Notices,
cut: `C`'s summary and, for each function, its two of the four as WP
printed them; for each other run, its summary, the four's verdicts, the
goals of its lines and the goals no prover proves. It scores nothing: it
fails only if a run gives no summary or no per-goal report, or is stopped
at its limit, or a copy cannot be made. Its artifact, `hmframe-probe`,
holds `C`'s files and `A`'s.

    python3 tools/probes/verify-184/hmframe_probe.py named
    python3 tools/probes/verify-184/hmframe_probe.py run vmacros/vdrivers/hashmap_verify.h

With `alone`, the notices are one for each run, its classes and the goals
in each but WP's and the three provers', and one for each later run against
the first, the goals whose class changes.

**Runs.** Run 1, VERIFY-184: `run C A`, the frames. Run 2, VERIFY-185:
`run C B BA every`. Run 3, VERIFY-186: `run C B alone every`. Closed at
VERIFY-187, which puts B's term in `hashmap_impl.h`: `steps` names
nothing, and the edits of `A`, `B` and `BA` no longer apply to the tree. Run
4, VERIFY-354: `run C N alone every`, what a change of `hashmap_insert` does
to its goals, before the change is made ('102). Closed again at VERIFY-356,
which makes the change: `insert.diff` no longer applies. The predictions and
their scores are in `docs/deviations.md`.
