# CBMC: bits.h for every input

Frama-C's WP proves `core/primitives/bits.h`'s contracts, but some of them
state less than the functions compute: `bits_popcount`'s, `bits_clz`'s,
`bits_ctz`'s, `bits_ffs`'s and `bits_fls`'s give a range, and `bits.h`
leaves their full specification to testing and fuzzing. CBMC, the bounded
model checker, decides a claim about C code by turning it into a SAT
problem, bit for bit, over every value of its inputs. `18 · CBMC` runs it
on each of `bits.h`'s eighteen functions (VERIFY-214).

| file | what |
|------|------|
| `bits.c` | a harness for each function, `harness_<function>`: its arguments nondeterministic, its contract's `requires` assumed, and what it computes asserted bit by bit, from a statement written here, not from its `ensures` nor its code; a bit or byte position is itself nondeterministic, so that the claim holds at each one. `control_false_claim`, a false claim about `bits_clz`, which must fail |
| `cbmc.py` | the runner: each harness on two paths, with CBMC's checks of undefined behaviour |

The two paths:

| path | what |
|------|------|
| `builtins` | `bits.h` as GCC compiles it: GCC's builtins (`CANON_BITS_GNUC`), which CBMC models |
| `fallback` | `-DCANON_BITS_FORCE_FALLBACK`: the portable code, which WP proves |

CBMC's checks beside the harnesses' claims: `--bounds-check
--pointer-check --signed-overflow-check --undefined-shift-check
--div-by-zero-check`, every loop unwound 65 times and checked to need no
more. Not `--conversion-check`, which also reports a conversion to an
unsigned type, which C defines (modulo), and so reports `bits_bswap16`'s
fallback, whose cast to `u16` of an `int` above 65535 its contract states;
nor `--unsigned-overflow-check`, unsigned arithmetic wrapping by C's rule.

A harness passes when CBMC says "VERIFICATION SUCCESSFUL" within 600
seconds. The control must fail on each path, by its one property: a run in
which CBMC finds nothing wrong there means nothing. Every function of
`bits.h` must have its harness, and every harness a function: a function
added to `bits.h` needs one here.

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py check

`run` writes each harness's output to `cbmc_out/`, run from the
repository's root; locally, on Ubuntu 24.04: `cbmc`, which preprocesses
with the system's `gcc`. `check` is `8 · Records'`.

**Trusted**: CBMC 5.95.1 (Ubuntu 24.04's package), its SAT solver,
MiniSat 2.2.1, and its models of GCC's builtins; the preprocessor, `gcc
-E`. CBMC shares no code with Frama-C, Why3 or the provers: a second
method over the same functions.

**Runs.** From VERIFY-214's run 1, enforced: measured before it with the
same package. The predictions and their scores are in
`docs/deviations.md`.
