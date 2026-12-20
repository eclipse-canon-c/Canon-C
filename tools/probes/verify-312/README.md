# VERIFY-312's probe: saturating_test at RX and the MSP430, measured first

VERIFY-311's run 1 (`2 · Platforms` #259) saw `saturating_test` fail
where the workspace that wrote `core/primitives/saturating.h` cannot run
it:

- at RX's three variants (`rx`, `rx-nofpu`, `rx-be`), at Release and
  RelWithDebInfo (`-O3`, `-O2`), its first case `u64 (0, 1)`; Debug (`-O0`) and
  MinSizeRel (`-Os`) pass;
- at the MSP430's large model at Debug, its first case
  `usize (2, CANON_USIZE_MAX)`, and the example
  `saturating_mul_usize(CANON_USIZE_MAX, 2u) == CANON_USIZE_MAX`; the
  other build types are not built, the assembler refusing a `CMPA`
  immediate.

The test prints the first case alone, its operands without the operation
or the values. VERIFY-312 pins the failures as measured, and this probe
measures what they are, in CI, with the jobs' own toolchains (GCC 13.3.0
for `rx-elf`, built from Ubuntu's source packages by
`tools/renesas/build.sh`; TI's msp430-gcc 9.3.1.11).

`satdiag_probe.py` builds each leg as its job in `2 · Platforms` does
(`tools/renesas/renesas.py`, `tools/msp430/msp430.py`: their support
files, CMake and their simulator), and at each build type:

1. runs `saturating_test` as built;
2. where it fails, prints in the log the code of the test's functions of
   the width that failed (`objdump -d`): the adapters, the header's
   functions where not inlined, the reference and what it inlines, the
   check;
3. builds `satdiag.c` with the flags and the link CMake gives the test
   (`flags.make`, `link.txt`; without `-Werror`) and runs it: the test
   again, its `main` renamed, and then every operation at each width's
   edge pairs, as the test takes them, compared with the reference; each
   case that disagrees is printed with the operation, the function's
   result, the reference's and, at an unsigned width, a plain C one's;
   last, what `saturating_mul_usize` computes on the way for the operands
   of the MSP430's failure.

| job | leg |
|-----|-----|
| `satdiag-rx` | `rx`, `rx-nofpu`, `rx-be`: each of the four build types |
| `satdiag-msp430` | the large model: each of the four build types |

Each build type posts a notice: the test's outcome and its `FAIL` lines,
then satdiag's counts and first cases; at the MSP430, a second with the
product's values.

**Its first run** (VERIFY-312's, `9 · Probes` #75) found that at RX the
test's reference is what is wrong: its 128-bit subtraction, not clamped
at 0, at `-O2` and `-O3` (at `-O3` in the test alone, satdiag's own run
of it passing); the library's functions and plain C agree. At the
MSP430's large model, `-O0`, the library's `saturating_mul_usize`
saturates none of the 365 edge pairs whose product overflows;
`CANON_USIZE_MAX / a` there is GCC 9.3's division at 20 bits, its
constant widened to 0xffffffff, 0x1000 at `a` = 0xfffff. Its listing
showed no code: RX's GCC puts an underscore before C names, and the
MSP430's listing stopped at the first instruction.

**Its second version** (VERIFY-313) lists each function from its symbol
over its size (`nm -S`), the underscore aside, in the test's binary and
in satdiag's, wherever the test fails; prints each leg's `C_FLAGS`; and
adds to `satdiag.c`, each in a notice of its own: the pieces of
`saturating_mul_usize`'s condition (`a == 0`, the quotient, the
comparison, the whole) and of the reference's `u64` subtraction (the
128-bit difference's high word, its sign, its comparison with 0), each a
function of its own called through a volatile pointer, so compiled
alone; two more product lines, (`CANON_USIZE_MAX`, `CANON_USIZE_MAX`) and
(3, `CANON_USIZE_MAX`); and a candidate pointer-width product, computed
at 64 bits where the width is 32 bits or fewer, as
`saturating_mul_u32` is, compared at the edges with the reference.

**What it found, and its close** (VERIFY-313, VERIFY-314). Both failures
are GCC's code. At the MSP430's large model, `-O0`, TI's GCC 9.3.1 folds
`b <= CANON_USIZE_MAX / a` into a multiplication-overflow check whose
code never sets its flag: "clr.b r10", the multiplication called and its
product discarded, then "mova r10, r12" and "cmpa #0, r12"; no product
saturated, on the hardware as under the simulator. At RX, GCC 13.3 at
`-O2` and `-O3` compiles the test's reference `ref_usub` to one "scne.l"
of `b != 0` used both to branch and, by "add #-1", for the 128-bit
difference's high word, where `b == 0` is meant; `h_ref_usub` reproduces
it alone, and the library's `saturating_sub_u64` is right. The candidate
product agreed at every leg. VERIFY-314 put it in the header, for
pointer widths of 32 bits or fewer, and kept RX's pin, naming the bug;
`steps` no longer says run, and the probe is closed.

Report-only: a job fails only if it cannot build at all
(no compiler, CMake does not configure). The file `steps` says whether it
runs; when it does not, each job skips its toolchain and posts that it did
not run. Its predictions and their scores are VERIFY-312's, in
`docs/deviations.md`.
