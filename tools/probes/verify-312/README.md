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
product's values. Report-only: a job fails only if it cannot build at all
(no compiler, CMake does not configure). The file `steps` says whether it
runs; when it does not, each job skips its toolchain and posts that it did
not run. Its predictions and their scores are VERIFY-312's, in
`docs/deviations.md`.
