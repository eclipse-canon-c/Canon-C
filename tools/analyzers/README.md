# The compilers' analyzers' pins

Three jobs of `3 · Static analysis & coverage` (`analysis.yml`) run a
compiler's own analyzer on every test: `gcc -fanalyzer`, GCC 14's static
analyzer (VERIFY-156), `msvc /analyze`, MSVC's code analysis
(VERIFY-157), and `clang --analyze`, Clang 18's static analyzer with
every checker it enables by default for C (VERIFY-160), which since
VERIFY-190 also starts at each function of the headers a test includes,
its arguments unknown. Each lists what
it finds and writes it as a table: where each finding is (the library,
the tests, or outside the repository, a system's header), its file, its
line and its kind (GCC's `-Wanalyzer-` kind, MSVC's warning code, or
Clang's checker). Since VERIFY-159 (Clang's since VERIFY-160), each
finding in the repository is argued in `docs/deviations.md`, and
`pins.txt` holds them by analyzer, file and kind: how many, and the
record that argues them. Findings outside the repository are listed by
the job and not pinned.

    python3 tools/analyzers/pins.py report ANALYZER FINDINGS   a job's findings against the pins
    python3 tools/analyzers/pins.py check                       each pin names a record that exists

Each job's last step runs `report` on its table and posts the result as a
notice; a difference fails the job. `8 · Records` runs `check`.

A finding is pinned by file and kind, not by line, so an edit that moves
it keeps its pin. A count changes only with a record that says why: a new
finding is fixed, or argued in a record that its pin names. GCC's
analyzer explores each test file's paths within a budget, so an edit to a
test can change which of its sites it reports (VERIFY-159 measured it);
the comparison then shows the new pair or count. MSVC places a finding in
a function that a macro defines at the line that expands the macro: one in
a `DEFINE_` macro's function is pinned at the test that instantiates it.

The pins are GCC 14.2.0's (Ubuntu's `gcc-14`, the job's runner,
ubuntu-24.04), MSVC 19.52's (Visual Studio 2026, `windows-latest` as
VERIFY-157 measured it) and Clang 18.1.3's (Ubuntu's `clang-18`,
ubuntu-24.04). Another version can find otherwise; a change of version
that changes a pin is a record's.

No claim that an analyzer finds everything: each reports what its own
analysis reaches.
