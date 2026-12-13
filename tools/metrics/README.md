# Metrics: each function's complexity and length, header by header

`metrics.py` runs Frama-C's Metrics plug-in on the units
`tools/size/size.py` measures: each public header alone, a generic module
instantiated for `u32`, a function counted for the header whose module
defines it, and `Result<_Bool, Error>`'s functions in a row of their own.
The code is as shipped (NDEBUG), at Frama-C's default machine model. The
counts are syntactic, on the code as Frama-C normalizes it: statements,
decision points, ifs, loops, gotos, assignments, exit points, calls,
pointer dereferences, and cyclomatic complexity. Nothing is proved.

A statement is one of the normalized code, not a line of source: an
initialized declaration is one, and a function with several `return`s
gets one, at a label, each `return` becoming an assignment to the result
and, unless the label comes next, a `goto` to it, the two in a block.
`semantics/error.h`'s `error_message`, 27 lines of source whose `switch`
returns 23 times, is 71 statements: the `switch`, three for each
`return`, and the one `return`.

`pins.txt` holds each function's cyclomatic complexity and, since
VERIFY-248, its statements, the length rule 4 of NASA's Power of Ten
bounds: a function no longer than a page, about 60 lines, one a
statement. The `metrics` job in `2 · Platforms` measures them all and
compares: a figure that changed, a function measured and not pinned, or
pinned and not measured, is a difference. `8 · Records` checks the file's
form. A change that moves a figure pins it again, with `metrics.py pin`
from its run's `metrics.csv`, in the same push, under its record.

The job's notices give the complexity's bands and the ten most complex
functions, and the statements' bands (up to 10, 11 to 20, 21 to 40, 41 to
60, over 60) and the ten longest; its log gives each header's most
complex function and its longest.

    python3 tools/metrics/metrics.py run [OUT]   measure and compare; metrics.csv to OUT
    python3 tools/metrics/metrics.py pin DIR     pins.txt from DIR/metrics.csv
    python3 tools/metrics/metrics.py check       pins.txt is well formed

VERIFY-081 (`docs/deviations.md`) set it up. Its pins were measured with
Frama-C 25; in its run 1, report-only, CI's Frama-C 29 gave every function
the same complexity, and since its run 2 a difference fails the job.
VERIFY-248 pins the statements, measured with Frama-C 25 too; in its run,
report-only, CI's Frama-C 29 gave every function the same statements, and
since VERIFY-249 a difference fails the job (`STATEMENTS_ENFORCED`).
`docs/power-of-ten.md` uses them for rule 4.
