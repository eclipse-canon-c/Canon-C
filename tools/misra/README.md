# The misra job's pins

The `misra` job (`3 · Static analysis & coverage`, `analysis.yml`) runs
cppcheck's MISRA C:2012 addon on the library's headers, twice since
VERIFY-334: as the platforms `unix64` and `unix32`. Its real findings
are those outside `canary/`, whose three intentional violations test the
instrument. Since VERIFY-068, each real finding is argued in
`docs/deviations.md`: a deviation (MISRA-DEV-nnn), or a finding of
cppcheck's that is not a violation (MISRA-TOOL-nnn). `pins.txt` holds them
by file and rule: how many, and the record that argues them; a platform's
name after the record means at that platform alone.

    python3 tools/misra/misra.py report unix64 REPORT unix32 REPORT
                                         the job's reports against the pins
    python3 tools/misra/misra.py pin unix64 REPORT unix32 REPORT
                                         write pins.txt from them
    python3 tools/misra/misra.py check   each pin names a record that exists

The job's last step runs `report` on its two reports,
`misra_report_unix64.txt` and `misra_report_unix32.txt`, and posts each
result as a notice; a difference fails the job (enforced since VERIFY-068's
run 3, report-only in its run 2). `8 · Records` runs `check`.

The platform is given because Cppcheck otherwise takes its host's, where
plain `char` is signed: in MISRA's essential types it is a type apart, and
rule 21.16 went unreported at three `memcmp` of text.

A finding is pinned by file and rule, not by line, so an edit that moves
it keeps its pin. A count changes only with a record that says why: a new
finding is fixed, or argued in a record that its pin names. cppcheck
reports at most one MISRA finding per line, so fixing one can bring up
another at the same line (`docs/misra-campaign.md`); the comparison then
shows it.

The pins are cppcheck 2.13.0's, the version of the job's pinned runner
(ubuntu-24.04). Another version reads other rules, and moving the runner
means re-pinning, with a record.

Not MISRA compliance: cppcheck's addon covers part of the guidelines and
is not a qualified checker (`docs/misra-campaign.md`).
