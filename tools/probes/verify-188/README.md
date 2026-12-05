# VERIFY-188's probe: the alignment checks QEMU makes, and a processor

The CI runs Canon-C's tests under QEMU's user mode at 32-bit Arm, big-endian
Arm, 32-bit PowerPC and s390x (`2 · Platforms`), and CompCert's at AArch64,
32-bit Arm, RISC-V and more (`3`'s CompCert legs). A test green under QEMU
is green under the checks QEMU makes. VERIFY-150 found one it leaves out:
on GitHub's arm64 runner, CompCert's `diag_test` stops with a bus error, a
store through a stack pointer that is not 16-byte aligned, which QEMU's
AArch64 translator does not check "for the sake of guest program
performance" (its source). This probe asks the next question, to-do item
'36: which alignment checks does QEMU make at each target, and which does
a processor make where one is at hand?

**The tests**, `align_probe.c`: one access a test, each an instruction
written out in assembly, at an address that instruction may require
aligned. Each runs in a child process, which catches SIGBUS, SIGSEGV and
SIGILL and reports the signal and its `si_code`, or `ok` and the value it
read. The first line gives the machine `uname` names: to 32-bit Arm code,
QEMU says `armv7l`, and an arm64 kernel running it itself `aarch64`, or
`armv8l` under `linux32` (run 1).

| target | tests |
|--------|-------|
| aarch64 | `ldr x`, `ldp x`, `ldar x` at +1; `ldxr x` at +1, `ldxr w` at +2; `ldadd w` (LSE) at +1 and at +14, across a 16-byte boundary; a store through `sp - 8` |
| arm (armhf) | `ldr` and `ldrh` at +1; `ldrd`, `ldm`, `ldrex` and `vldr d` at +2 |
| ppc | `lwz`, `lhz` and `lfd` at +1; `lwarx` at +2 |
| s390x | `l` and `lg` at +1; `cs` at +2, `csg` at +4 |
| riscv64 | `lw` and `ld` at +1; `lr.w` and `amoadd.w` at +2 |
| x86_64 | `mov q`, `lock xadd l` and `lock cmpxchg q` at +1 |

**The legs**, `align_probe.py run LEG`, each a job:

- `x86_64`, on `ubuntu-24.04`: built static by each target's GCC from
  Ubuntu's archive and run under `qemu-aarch64`, `qemu-arm`, `qemu-ppc`,
  `qemu-s390x` and `qemu-riscv64`, Ubuntu's QEMU 8.2.2 as the CI's tests
  use it; and built by the runner's GCC and run on its processor.
- `aarch64`, on `ubuntu-24.04-arm`: built by the runner's GCC and run on
  its Arm processor and under `qemu-aarch64`; built by
  `arm-linux-gnueabihf-gcc` and run on the processor, where it can run
  32-bit code, and under `qemu-arm`. A 32-bit run the processor cannot
  start is reported, not failed; the notice names any QEMU handler
  `binfmt_misc` has, which would run it under QEMU instead.

**Output.** Each run's lines in the log, and a notice with its tests
grouped by outcome and the QEMU version or the processor. It scores
nothing: it fails only if a build fails, or a run does not finish. Its
files are its artifacts, `align-probe-x86_64` and `align-probe-aarch64`.
The file `steps` says whether it runs (`run`).

    python3 tools/probes/verify-188/align_probe.py named
    python3 tools/probes/verify-188/align_probe.py run x86_64

**What run 1 found** (VERIFY-188). GitHub's Arm runner is a Neoverse N2,
with FEAT_LSE2. Where a processor is at hand, QEMU 8.2.2 makes each check
tried but one, AArch64's on the stack pointer, which VERIFY-150 found:

| target | access | under QEMU | on the processor |
|--------|--------|------------|------------------|
| aarch64 | `ldr x`, `ldp x`, `ldar x` and `ldxr x` at +1; `ldxr w` at +2; `ldadd w` at +1 | completes | completes |
| aarch64 | `ldadd w` at +14, across a 16-byte boundary | SIGBUS | SIGBUS |
| aarch64 | a store through `sp - 8` | completes | SIGBUS |
| arm | `ldr` and `ldrh` at +1 | completes | completes |
| arm | `ldrd`, `ldm`, `ldrex` and `vldr d` at +2 | SIGBUS | SIGBUS |
| ppc | `lwz`, `lhz` and `lfd` at +1; `lwarx` at +2 | completes; SIGBUS | none at hand |
| s390x | `l` and `lg` at +1; `cs` at +2, `csg` at +4 | completes; SIGILL | none at hand |
| riscv64 | `lw` and `ld` at +1; `lr.w` and `amoadd.w` at +2 | completes; SIGBUS | none at hand |
| x86_64 | `mov q`, `lock xadd l` and `lock cmpxchg q` at +1 | not run | completes |

The processor runs 32-bit Arm code itself: since VERIFY-189,
`2 · Platforms`' `armhf-native` runs armhf's tests on it.

**Runs.** Run 1, VERIFY-188. Run 2, VERIFY-189: the probe as run 1 ran
it, this README and a comment in `align_probe.c` corrected on `uname`. The
predictions and their scores are in `docs/deviations.md`.
