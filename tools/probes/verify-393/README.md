# VERIFY-393's probe: Eva stops after `cstr_join`

Frama-C 29's Eva stopped on `tools/eva/programs/util.c` at every machine model,
once it had analysed `util/str/str_join.h`'s `cstr_join`, with an assertion of its
own that failed (`builtins_string.ml`, line 261; exit 125). Frama-C 25 runs the
program to its end. The assertion, the same in both, is in Eva's search for the end
of a string: the state it is to search is one that Eva knows nothing of. That search
is made again when a function is done, by the Inout plug-in, for each assertion and
loop invariant of the function that asks for `strlen`. Two of `cstr_join`'s loop
invariants ask for it in the state the function began in; no other annotation of the
library that Eva reads does. They are for WP's proof alone, and since VERIFY-393 Eva
is not given them.

`eva_string_probe.py` runs Eva on eight small programs, which differ in one
annotation, and on `util.c` in two forms:

| program | the annotation |
|---------|----------------|
| `t0_pre` | a loop invariant that asks for `strlen` as the function began |
| `t1_here` | the same of `strlen` now |
| `t2_ensures` | `strlen` as the function began, in the contract only |
| `t3_assert` | `strlen` as the function began, in an assertion |
| `t4_byte` | a character as the function began, in a loop invariant |
| `t5_string` | `valid_read_string` as the function began, in a loop invariant |
| `t6_label` | `strlen` at a label in the body |
| `t7_library` | `cstr_join`'s two, for a table of two texts |
| `u0_read` | `util.c`, with `cstr_join`'s two for Eva to read, in a copy |
| `u1_control` | `util.c` as it is |

It runs in `9 · Probes` (`probes.yml`, `evaerror-probe`), after VERIFY-066's,
report-only. Its predictions and their scores are VERIFY-393's, in
`docs/deviations.md`.

    python3 tools/probes/verify-393/eva_string_probe.py

Each small program compiles with `gcc -std=c11 -Wall -Wextra -Werror`, runs and
returns 0, and Frama-C 25 analyses each to its end.
