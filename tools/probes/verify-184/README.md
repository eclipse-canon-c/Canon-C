# VERIFY-184's probe: hashmap's four frame goals, as WP states them

`frama-c-hashmap` pins four goals that no prover proves, all of them parts
of the frame of `hashmap_insert` or `hashmap_remove`, `assigns map->len,
map->slots[0 .. map->capacity - 1]`:

    typed_cast_hashmap_insert_assigns_exit_part10
    typed_cast_hashmap_insert_assigns_normal_part18
    typed_cast_hashmap_remove_assigns_exit_part12
    typed_cast_hashmap_remove_assigns_normal_part022

The job's log names them; it prints no goal's text, and no one has read
it. VERIFY-175 placed them, from WP's source, as the check of a loop's
`loop assigns` against the function's frame, on the normal exit and on an
exit through a call: insert's probe loop and remove's shift loop, the two
loops whose `loop assigns` names the slots through `map->capacity`, a field
of the map, which the loop's state need not share with the function's
entry, where the frame is read. This probe prints the four as WP states
them, and tries one repair.

| run | what |
|-----|------|
| `C` | the tree as committed: the two functions' frames (`-wp-prop=@assigns`) |
| `A` | a copy of what the unit reads, `core/`, `semantics/`, `data/` and the driver, in which each of the two loops states too that `map->capacity` and `map->slots` keep their values at the function's entry (`loop invariant map->capacity == \at(map->capacity, Pre);` and the same of `map->slots`): the frames and the loop invariants (`-wp-prop=@assigns,@invariant`) |

WP runs as the unit's job runs it: Typed+Cast, `-wp-rte`, `-wp-split`,
Alt-Ergo, Z3 and CVC5 at 120 s, the unit's preprocessing under `-CC`; on
the two functions alone (`-wp-fct`), with `-wp-print`. `A` runs from the
copy's root with `C`'s arguments, because Frama-C's preprocessing puts its
own `-I .` before the arguments it is given (its manual: the default
command is `gcc -C -E -I .`), so an `-I` to a copy would lose to the
tree's own `data/`. A run whose `-wp-prop` gives an error, no summary or
no goal runs again on every goal of the two functions. A run is stopped
after 60 minutes.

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
not proved, each function's printed frame goals with their names, and the
full text of the goals paired with the four; for `A`, the goals of the
lines it adds too. Four notices give the same, cut: `C`'s summary, one for
each function with its two goals' title, effect, provers and conclusion,
and `A`'s summary, with the four's verdicts and the goals of its added
lines. It scores nothing: it fails only if a run gives no summary or no
per-goal report, or is stopped at its limit, or the copy cannot be made.
Its files are its artifact, `hmframe-probe`.

The file `steps` says whether it runs (`run`); otherwise the job skips
Frama-C's setup and posts that it did not run.

    python3 tools/probes/verify-184/hmframe_probe.py named
    python3 tools/probes/verify-184/hmframe_probe.py run vmacros/vdrivers/hashmap_verify.h

**Runs.** Run 1: `run`. The predictions and their scores are VERIFY-184's,
in `docs/deviations.md`.
