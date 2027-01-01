# Machine models for the core/ proofs (VERIFY-060)

Frama-C ships no machine model ("machdep") for Arm or RISC-V. The models here
are generated with Frama-C 29's `make-machdep` from the cross-compilers named
in `generate.sh`, which compiles small test files with each and runs nothing
on the target. They state what the proofs at each target assume: type sizes
and alignments, the signedness of `char`, the byte order, the C library's
constants and the compiler's predefined macros. They are part of the
proofs' trusted base: a wrong size here would make a proof at that target
wrong.

| file | target | compiler and flags |
|------|--------|--------------------|
| `machdep_cortex_m4.yaml` | Cortex-M4, bare metal | `arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16` |
| `machdep_rv32_ilp32.yaml` | RV32, bare metal | `riscv64-unknown-elf-gcc --specs=picolibc.specs -march=rv32imac -mabi=ilp32` |
| `machdep_rv64_lp64.yaml` | RV64, bare metal | `riscv64-unknown-elf-gcc --specs=picolibc.specs -march=rv64imac -mabi=lp64 -mcmodel=medany` |
| `machdep_arm_linux_gnueabihf.yaml` | 32-bit Arm Linux | `arm-linux-gnueabihf-gcc` |
| `machdep_rv64_linux_gnu.yaml` | RV64 Linux | `riscv64-linux-gnu-gcc` |
| `machdep_aarch64_linux_gnu.yaml` | AArch64 Linux | `aarch64-linux-gnu-gcc` |
| `machdep_ppc32_linux_gnu.yaml` | 32-bit PowerPC Linux, big-endian | `powerpc-linux-gnu-gcc`; its macros with `-std=c11` |
| `machdep_msp430_small.yaml` | MSP430X, small memory model: `int`, `size_t` and pointers of 16 bits | TI's `msp430-elf-gcc` 9.3.1.11 `-mcpu=msp430x -msmall`, the compiler and flags of `platforms.yml`'s `msp430` job |

The PowerPC model's predefined macros are taken in ISO C mode. In GNU mode
that compiler predefines `bool`, `vector`, `pixel` and `_Bool` as
themselves, keywords it reads only in AltiVec declarations, and Frama-C,
reading them as plain macros, cannot parse a unit that includes
`<stdbool.h>` first (VERIFY-060, phases A2 and A3). Its wrapper adds
`-std=c11` when the macros are read, and only then: in full ISO mode glibc's
headers also leave out `NSIG`, `PATH_MAX` and other POSIX constants that the
model's library fields read. The proofs also run at Frama-C's own `ppc_32`,
which states the same ABI on every fact the core units use, and at its
`msvc_x86_64` (LLP64).

The proofs at Cortex-M4 also pass `-enums gcc-short-enums`, the enum layout
of `arm-none-eabi`, which no field of a model states.

The MSP430 model ('18, VERIFY-191 to VERIFY-197) is of the one compiler here
that is not an Ubuntu package: `machdeps.yml` fetches TI's MSP430-GCC as
`platforms.yml`'s `msp430` job does, its SHA-256 pinned, and puts it on
`PATH` before `generate.sh` runs. Frama-C's own 16-bit models, `x86_16` and
`gcc_x86_16`, have 32-bit pointers, unlike MSP430's. The model keeps what
`make-machdep` gave, the two macros TI's GCC 9 defines for `__has_include`
among them, which Frama-C's preprocessing redefines with a warning and
which no unit of the library uses. At this model, `sizes.h`'s Tier 1
`#error` refuses the five units of Tier 1 among the ten `check.sh` parses
(`ptr.h`, `memory.h`, `arena.h`, `pool.h`, `region.h`): `check.sh` lists
them as refused by design, and does not count them as failed reads.

**Four more**, in `more/` ('70, VERIFY-359, VERIFY-366). `generate.sh OUTDIR
more` makes them, `machdeps.yml`'s `machdeps-more` compares them with the
committed ones, has Frama-C read each, and gives each in a line (`line.py`):

| file | target | compiler and flags |
|------|--------|--------------------|
| `more/machdep_aarch64_none.yaml` | AArch64, bare metal (Cortex-A78AE) | `aarch64-linux-gnu-gcc --specs=picolibc.specs -mcpu=cortex-a78ae` |
| `more/machdep_cortex_r52.yaml` | Cortex-R52, bare metal | `arm-none-eabi-gcc --specs=picolibc.specs -mcpu=cortex-r52 -mthumb -mfpu=neon-fp-armv8 -mfloat-abi=hard` |
| `more/machdep_leon3.yaml` | SPARC LEON3, big-endian, plain `char` signed | `sparc-elf-gcc -mcpu=leon3`, which `platforms.yml`'s `leon` job builds |
| `more/machdep_tricore_tc39xx.yaml` | TriCore TC39x, `long long` and `double` aligned at 4 | `tricore-elf-gcc -mcpu=tc39xx`, which its `tricore` job builds |

The last two compilers come from the Actions cache: one the cache has lost is
said in a notice, and its model is not compared in that run. The proofs run
at LEON3 and TriCore, the two whose data model no other has; the other two
are RV64's and Cortex-M4's in every size and alignment the units use, and
nothing is proved at them. The PowerPC e200's model came out wrong, generated
with NXP's GCC 4.9.4, and is not kept; `ppc32_linux_gnu` has its data model.

**How these files were made.** The first five were generated in CI by
`10 · Machine models` #1 (VERIFY-060, phase A) and copied from its log, which
prints each in full; the job's artifact cannot be downloaded in the session
that committed them. One field was changed: `compiler`, which read the path
of the wrapper `generate.sh` then used and now reads `gcc`. The AArch64
model was copied, unchanged, from `10 · Machine models` #2's log (phase A2),
the PowerPC one from #3's (phase A3), and the MSP430 one from #15's
(VERIFY-197; #12 to #15 gave it alike). A model is in Frama-C's GCC mode
when that field is `gcc`, as Frama-C's `gcc_x86_32` and `gcc_x86_64` are;
its default `x86_64`, at which most proofs run, reads `generic` (Frama-C
29), and its `ppc_32` reads `clang`. `generate.sh` names each wrapper `gcc`,
so that it generates that field itself, and `check.sh` checks that the mode
changes no unit's code. The job compares each committed model with a fresh
generation (`compare.py`), and fails if one differs (since phase C): a
model that no longer regenerates the same is regenerated, reviewed and
committed again, as these were. The four Linux models were, from
`10 · Machine models` #23's log, when Ubuntu's cross-compilers moved to
`13.3.0-6ubuntu2~24.04.2`: their `version` alone differed (VERIFY-247).

`check.c` and `check.sh` read what Frama-C sees at each model, parse the ten
core/ units at each, and compare each unit's code outside and in GCC mode.
`packages.txt` lists the Ubuntu packages of the compilers and of the Linux
targets' C library headers, installed without the packages apt recommends.

The proofs at these models are `.github/workflows/proofs-machdeps.yml`,
enforced on `pins/<unit>.<class>.txt`: for each core/ unit and class of
models (ilp32, lp64, llp64), the proved line and the unproved goals, which
phase B's three runs gave alike at every model of the class. LEON3 and
TriCore are a class of their own, ilp32s, ILP32 with a signed `char`
(VERIFY-368): arena, pool and region leave two goals more there, as they do
at x86-64 and at LLP64, where `char` is signed too. The proofs at
the MSP430 model are `machdeps.yml`'s job `wp-msp430`, enforced on the pins
of the 16-bit class, `pins/<unit>.ip16.txt`: for each unit below Tier 1,
`core/`'s seven and six of `semantics/` and `data/`, what VERIFY-192, 194 and
195's runs gave alike, and of `saturating.h` what VERIFY-433's did. The proofs at Cortex-M4 of the sixteen units of
`semantics/` and `data/` are its job `wp-cortex-m4`, enforced since
VERIFY-212 on the pins of the Cortex-M4 class, `pins/<unit>.cortex_m4.txt`:
what `10` #18 and #19 gave alike. The families of `7 · Proofs: -CC`, `algo/`'s and
`util/`'s among them, are proved at the Cortex-M4 by that workflow's own job
`cortex-m4`, which takes its rows from the matrix there (`families.py`), on
`vmacros/vdrivers/cc_pins/cortex_m4/<family>.txt`; and `saturating.h` at each
class but the Cortex-M4's own by the two jobs above and `11`: both since
VERIFY-433, held since VERIFY-437. `gate.py` asks of a job's output what each
of these jobs asks: that its proved line and its unproved names are the
pin's (VERIFY-423). A goal that a prover finds only in most of its 120 seconds
is a `slow` line in the pin file: one run has it and another does not, and
either is as pinned. `check_pins.py` checks that each goal
any of these pins leaves unproved, a slow one too, is one the unit's x86_64
job pins (the stack's at Cortex-M4, cc-vec's), but those it lists, each with
the record that argues it. The char probe (`.github/workflows/probes.yml`) proves arena at copies
made by `flip_char.py`: a model with only the signedness of `char`
changed.
