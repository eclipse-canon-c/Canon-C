# CBMC: bits.h, checked.h, compare.h and ptr.h for every input

Frama-C's WP proves the contracts of `core/primitives/`, and CBMC, the
bounded model checker, checks the same functions by another method: it
turns a claim about C code into a SAT problem, bit for bit, over every
value of its inputs, and decides it. `18 · CBMC` runs it on each function
of four headers, a harness for each (VERIFY-214 to VERIFY-217).

| unit | header | what each harness asserts |
|------|--------|---------------------------|
| `bits.c` | `core/primitives/bits.h`, eighteen functions | what the function computes, bit by bit or byte by byte, from a statement written there, not from its `ensures` nor its code; for popcount, clz, ctz, ffs and fls, whose contracts give a range, the whole of it (VERIFY-214) |
| `checked.c` | `core/primitives/checked.h`, thirty functions | addition, subtraction and multiplication: true exactly when the exact result, computed in a type twice as wide, fits the type, and then that result stored; division and modulo: false exactly where C leaves the operation undefined (a zero divisor; for `isize`, `CANON_ISIZE_MIN` by -1), with no division by zero or overflow on any input, the quotient and remainder then C's own (VERIFY-215) |
| `compare.c` | `core/primitives/compare.h`, twenty-four comparators | which of -1, 0 and 1 each returns, for every pair of values, where its contract gives the range: the integers' order, ascending or descending; for `f32` and `f64` a NaN after every number and equal to a NaN, found by CBMC's own test of NaN, not by `x != x`, and -0.0 equal to 0.0, as IEEE 754 compares them; descending, the reverse (VERIFY-216) |
| `ptr.c` | `core/primitives/ptr.h`, twenty-one functions | an alignment by shifts, not by the masks of its code or contract: the least multiple at least a size or an address, the greatest at most, the least padding to one; an offset, a difference and a range by offsets in one object, not by the addresses its code compares; `NULL` where the function takes it; and that no contract of `ptr.h` fails where its `requires` hold, its handler failing the harness. Its pointers point into an object of any size below 2^56 bytes, the offsets CBMC models (VERIFY-217) |

Each harness, `harness_<function>`, takes its arguments as CBMC's
nondeterministic values and assumes its contract's `requires`; a bit or
byte position is nondeterministic too, so that the claim holds at each
one. Each unit's `control_false_claim` states something false, and must
fail. `cbmc.py` is the runner. Each harness of `bits.c` and `checked.c`
runs on two paths; `compare.h` and `ptr.h` have no builtin, and one path,
`portable`:

| path | what |
|------|------|
| `builtins` | the header as GCC compiles it: GCC's builtins (`CANON_BITS_GNUC`, `CANON_HAS_BUILTIN_OVERFLOW`), which CBMC models |
| `fallback` | `-DCANON_BITS_FORCE_FALLBACK`, `-DCANON_CHECKED_FORCE_FALLBACK`: the portable code, which WP proves |

CBMC's checks beside the harnesses' claims: `--bounds-check
--pointer-check --signed-overflow-check --undefined-shift-check
--div-by-zero-check`, every loop unwound 65 times and checked to need no
more; for `ptr.c`, its pointer arithmetic too, `--pointer-overflow-check
--pointer-primitive-check`. Not `--conversion-check`, which also reports a conversion to an
unsigned type, which C defines (modulo), and so reports `bits_bswap16`'s
fallback, whose cast to `u16` of an `int` above 65535 its contract states;
nor `--unsigned-overflow-check`, unsigned arithmetic wrapping by C's rule.

**Solvers.** CBMC solves with MiniSat 2.2.1, its own. Multiplication wider
than 16 bits is hard for a SAT solver: `harness_checked_mul_u32` did not
finish in ten minutes. Six runs, `cbmc.py`'s `SOLVERS`, solve with Z3,
Ubuntu's `z3` package, which decides each in seconds (VERIFY-215, the
author's choice): `harness_checked_mul_u32` on both paths, and
`harness_checked_mul` and `harness_checked_mul_u64` on GCC's builtins;
`harness_ptr_elem` and `harness_ptr_elem_const`, an index times an
element size, which MiniSat did not decide in three minutes (VERIFY-217).
Four runs, `UNDECIDED`, are not run: no solver tried, MiniSat, Z3 or
CVC5, decides them in minutes (VERIFY-215 says which and how long), and WP
and the tests hold them: the 64-bit fallback's overflow check by
division, `harness_checked_mul` and `harness_checked_mul_u64`, and
`harness_checked_mul_isize` on both paths.

**A false report, set aside.** CBMC 5.95.1 reports every negative
difference of two pointers as a signed overflow: its test of an overflow
of `p - q`, for two pointers into one object, is exactly `p < q`, while
the difference it computes is right; VERIFY-217 measured both, with CBMC.
`ptr_diff` returns negative differences by its contract, so its harness's
property `ptr_diff.overflow.1` fails. `cbmc.py`'s `SET_ASIDE` sets it
aside strictly, as the author chose: the harness is verified when exactly
that property fails and every other holds, and should it hold, on a CBMC
that no longer reports it, the run fails until the entry goes. CBMC
decides each property apart, a failed one not assumed after it, so the
harness's own claim, the offsets' difference, holds for every pair.

A harness passes when CBMC says "VERIFICATION SUCCESSFUL" within 600
seconds. Each control must fail on each path, by its one property: a run
in which CBMC finds nothing wrong there means nothing. Every function of a
header must have its harness, and every harness a function: a function
added to `bits.h`, `checked.h`, `compare.h` or `ptr.h` needs one here.

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/checked.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/compare.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ptr.c
    python3 tools/cbmc/cbmc.py check

`run` writes each harness's output to `cbmc_out/`, run from the
repository's root; locally, on Ubuntu 24.04: `cbmc`, which preprocesses
with the system's `gcc`, and `z3`. `check` is `8 · Records'`: the
functions and the harnesses one for one, each undecided run named in its
record, and each property set aside named in its.

**Trusted**: CBMC 5.95.1 (Ubuntu 24.04's package), its SAT solver,
MiniSat 2.2.1, and its models of GCC's builtins and of a pointer, an
object and an offset in it; Z3 4.8.12 (Ubuntu's) for the runs it solves;
the preprocessor, `gcc -E`. CBMC shares no code with Frama-C, Why3 or the
provers; Z3 is also one of WP's provers, there 4.15.2, pinned by the
Frama-C setup.

**Runs.** From each record's run 1, enforced: measured before it with the
same packages. The predictions and their scores are in
`docs/deviations.md`.
