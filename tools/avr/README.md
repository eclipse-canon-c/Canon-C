# The tests on AVR: `avr`

`2 · Platforms`' `embedded` job checks the README's platform tiers on AVR
with Ubuntu 24.04's avr-gcc 7, whose `double` has 32 bits: `types.h`
refuses it (VERIFY-048). The README names the way past that refusal,
`-mdouble=64`, GCC 10 and later. The job `avr` builds each test of
`CMakeLists.txt` with Ubuntu 26.04's avr-gcc 14 and avr-libc 2.2 at
`-mdouble=64`, on GitHub's `ubuntu-26.04` runner, and runs it under simavr
(VERIFY-213). A test passes when its exit status is 0.

| MCU | flags | run on |
|-----|-------|--------|
| `atmega1284p` | `-mmcu=atmega1284p -mdouble=64`, `CANON_LIFETIME_NO_ATOMICS` (AVR has no atomic) | `simavr -m atmega1284p -f 16000000` |

The ATmega1284P is the AVR with the most RAM, 16 KB, of those simavr
models, with 128 KB of flash (`avr51`). Its `int`, pointers and `size_t`
have 16 bits, so Tier 1 refuses it (`sizes.h`): a test that includes a
Tier 1 header is not built, and those that build are the tests of the
headers below it, as at MSP430X (`tools/msp430/`). Its `double` has 64
bits at `-mdouble=64`, computed in software by GCC's libf7; plain `char`
is signed. AVR keeps a program's constant data, its strings among them,
in RAM.

| file | what |
|------|------|
| `support.c` | linked into each test, with `-Wl,--wrap=exit -Wl,--wrap=abort`: a stream on USART0 for avr-libc's `stdout` and `stderr`, which have none until a program gives them one, set before `main`; and `exit` and `abort` wrapped to print `canon-avr: exit N` or `canon-avr: abort` at the start of a line, then to sleep with interrupts off, where simavr ends the run (avr-libc's own `exit` loops forever, which simavr does not stop) |
| `toolchain.cmake` | CMake's toolchain file: the MCU's flags, `support.c`'s object and wrappers at the link, and simavr as the tests' emulator |
| `pins.txt` | the tests that do not pass, and why |

simavr prints USART0's output on standard error, a line at a time,
each control character, the line's end among them, as `.`; `avr.py`
takes that last `.` away and reads the status from `support.c`'s line:
N, or 134 for an abort. A test that prints neither has no status, and
fails.

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that the run carries a program's output and
exit status, and prints the type sizes as the MCU has them, its RAM and
flash, and how its `double` treats a NaN: GCC 14.3's libf7 answers `!=`
false when an operand is a NaN (`pins.txt`).

**The pins**, `pins.txt`: each line a test, the MCUs (`all`,
`atmega1284p`) and build types it holds for, and what the test does there
(`not-built`, `fails N`, N the lines of its output that begin with
`FAIL`, or `times-out`), and why. A test the pins do not name must pass.
An outcome other than its pin's is a difference, which fails the job
unless the run is `--report-only`.

    python3 tools/avr/avr.py run atmega1284p [BUILD...] [--report-only]
    python3 tools/avr/avr.py check

`run` builds into `avr_out/`, run from the repository's root; locally,
on Ubuntu 26.04: `gcc-avr`, `avr-libc` and `simavr`. `check` is
`8 · Records'`.

**Runs.** From VERIFY-213's run 1, enforced: the pins measured before it
with the same packages. The predictions and their scores are in
`docs/deviations.md`.
