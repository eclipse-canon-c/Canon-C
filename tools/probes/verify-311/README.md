# VERIFY-311's probe: saturating.h's proof, measured first

`core/primitives/saturating.h` (VERIFY-311) has thirty functions, each
with a contract whose behaviors are complete and disjoint, `assigns
\nothing`. No unit of `tools/agreement/agreement.py` includes the header,
and the workspace that wrote it has no WP (Ubuntu's Frama-C package has
no WP plugin; CI's is Frama-C 29). The probe proves it in CI as its unit
will, `frama-c-saturating`, before any job pins a figure: a later record
turns what it measures into the unit's job and its pins. VERIFY-312's
run measures it a second time (`steps`).

The unit is `checked.h`'s form: the header, WP's typed model, `-wp-rte`,
`-wp-split`, 120 s, and the core units' preprocessing
(`agreement.py`'s `CORE`). `saturating_probe.py` gives `agreement.py` the
unit, in memory, and runs:

| part | what |
|------|------|
| `proof` | Alt-Ergo, Z3 and CVC5 together, as the unit's proof job will run them (its command, and `-wp-report-json`): WP's summary, the goals by function, any goal not proved |
| `alt-ergo`, `z3`, `cvc5` | each prover alone, as `13 · Prover agreement` runs a unit (`agreement.py`'s `run`) |
| `smoke` | WP's smoke tests, as `16 · Smoke tests` runs them on a unit (`smoke.py`'s `one`): how many, and those that fail |
| report | the three single-prover runs sorted as `agreement.py` sorts a unit's goals; the goals one or two provers prove alone are the lines of the unit's pin file in `tools/agreement/pins/` |

Report-only: a part fails only if a WP run gives no summary or no report,
or is stopped at 230 minutes. The file `steps` names the parts that run;
a part it does not name posts that it did not run.

**Closed** (VERIFY-316). Its three runs, #74, #75 and #77, measured the
same: WP 963 of 963 with the three provers, Alt-Ergo alone 947, Z3 963,
CVC5 957, the same sixteen goals proved by one or two provers alone, and
166 smoke tests passing. VERIFY-316 pins them: `frama-c-saturating` in
`4 · Proofs: core/`, `tools/agreement/pins/frama-c-saturating.txt` and
`tools/smoke/pins/frama-c-saturating.txt`. `steps` no longer names a part.
