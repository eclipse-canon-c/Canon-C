# VERIFY-254's probe: CPAchecker's defects, and another CPAchecker

`19 · CPAchecker` pins CPAchecker 4.3, the newest release (2026-11-19).
Two of its defects keep runs out of it:

- **GCC's atomics.** It stops building its model of a program at a call
  of GCC's `__atomic_fetch_add` that initializes a local, as
  `lifetime.h`'s counter does at its atomic levels: `lifetime.c`'s `c11`
  and `gnu` paths, and the `debug` paths of `arena.c`, `pool.c` and
  `region.c`, give no verdict (VERIFY-241's F8, VERIFY-242). These are 58
  of the 154 runs CBMC verifies and CPAchecker does not hold
  (`docs/verification.md`, "CBMC and CPAchecker, side by side").
- **A conditional it cannot type**, between a function and a null pointer
  constant: it did not parse `ownership.c`, and threw on `region.c`, until
  each chose with `if`s (VERIFY-242 to VERIFY-244).

This probe asks whether another CPAchecker does better, by default its
development version, the Docker image `sosylab/cpachecker:dev`, built
from CPAchecker's trunk, which has moved since 4.3 (the author's choice,
2026-12-14). It is the workflow
`9 · Probes (manual): CPAchecker versions`, run by hand only; its input
`image` names any image with CPAchecker in `/cpachecker`, such as a later
release's.

**The reproducers**, each a small program a defect stops, with nothing in
it that can fail, a claim or a signed operation, so that a CPAchecker
that reads it answers TRUE:

| program | the form | what 4.3 did with it in `tools/cbmc/` |
|---------|----------|---------------------------------------|
| `atomic_init.c` | a local initialized by `__atomic_fetch_add`, as `lifetime.h` at levels 1 and 2 | stopped building its model: `ClassCastException`, a function call taken for an expression (VERIFY-241) |
| `null_conditional.c` | a function pointer initialized by `c ? f : d ? g : NULL` | did not parse `ownership.c`: "Failure to determine type of expression of initializer" (VERIFY-242) |
| `hook_conditional.c` | a function's result `c ? (Hook)NULL : d ? f : g`, stored in a struct and called through it, as `region.h`'s hooks are | threw on each `region.c` run that reached it: `UnsupportedOperationException` (VERIFY-242, VERIFY-243) |

**The jobs**:

- `reproducers`: the three under CPAchecker 4.3, its archive and checksum
  `19`'s, and under the image's CPAchecker, each under both
  configurations `19` runs a harness under, the default one's claims
  check and the signed-overflow analysis, as each defect stopped both
  there; 60 s of CPU a run (`repro.py`).
- `atomics`, a job per unit: the paths on GCC's atomics under the image's
  CPAchecker, through `tools/cpachecker/cpachecker.py`, both checks: the
  claims check report-only, each path within 20 minutes, and the
  signed-overflow check, which holds nothing on those measured paths,
  within 10.

The image's CPAchecker is taken out of it (`take.py`) and run on the
runner's Java, as `19` runs 4.3, not on the image's own. Its digest and
date are a notice.

**Output.** Each verdict, or the line that says why there is none, is a
notice; so are each CPAchecker's version and the image's digest. It scores
nothing: a step fails only where the probe cannot run, an image not
pulled or without CPAchecker. Each run's output is an artifact,
`cpachecker-probe-reproducers` and `cpachecker-probe-<unit>`.

    python3 tools/probes/verify-254/take.py sosylab/cpachecker:dev DIR
    python3 tools/probes/verify-254/repro.py --tool DIR LABEL

**What follows**: where the development version reads what 4.3 does not,
the next release should, and `19` takes it when it is out; where it does
not, the reproducers go to CPAchecker's maintainers, the author's to
send.
