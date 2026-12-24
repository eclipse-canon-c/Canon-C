# CodeQL

`22 · CodeQL` (`.github/workflows/codeql.yml`) runs GitHub's analyzer,
CodeQL, on this repository since VERIFY-350. CodeQL makes a database of a
code base and runs queries on it, among them those that follow a value from
where it comes in to where it does harm.

| job | what it reads | its queries |
|-----|---------------|-------------|
| `cpp` | the library in C, as the 63 tests compile it with GCC in Debug, and the tests | `security-and-quality`, the widest of CodeQL's standard suites |
| `cpp-portable` | the same, built with the portable paths of `checked.h` and `bits.h` and with `CANON_LIFETIME=debug` | `security-and-quality` |
| `actions` | the workflows and actions of `.github/` | `security-and-quality` |
| `python` | the scripts of `tools/` | `security-extended`: security alone |

    python3 tools/codeql/codeql.py canary LANGUAGE
    python3 tools/codeql/codeql.py report BUILD SARIF DATABASE
    python3 tools/codeql/codeql.py check

`report` lists every finding in the job's log, by query, with its file, its
line and CodeQL's words, and posts three notices: how many findings, where
and of which queries; how many of the files CodeQL was to read are in its
database, each other named in the log; and whether the findings are as
pinned.

**The pins.** `pins.txt` holds the findings by language, file and query: how
many, and the record in `docs/deviations.md` that argues them. A new finding
is repaired, or argued in a record that its pin names; a finding that is
gone takes its pin with it. Either way the job fails until the pins say so.
`8 · Records` runs `check`. `cpp-portable` is held to the same pins, but
where a line names it: that line is its own, in place of the language's
(VERIFY-355; measured first at VERIFY-353).

**The contracts.** The library's ACSL annotations are clauses with
semicolons and braces in comments, and CodeQL's query for code that was
commented out takes hundreds of them for it. A finding of that query at a
line that opens an annotation (`/*@`, `//@`) is counted apart. At any other
comment it is a finding like another.

**The canary.** A tool that finds nothing may be one that did not look.
`canary` writes a file with one known defect into the job's checkout, for
the database to hold, and the job fails if CodeQL does not find it: in C a
format string from the command line, in a workflow a comment's text put into
a script, in Python a request's text given to `eval`. The three files are in
`codeql.py`, not in the repository, so that no other tool takes one for a
defect of the project's.

**What it does not say.** CodeQL's queries look for known kinds of mistakes;
none claims to find every one. It reads the code as a build compiles it:
`CANON_NO_REQUIRE` and a build without a C library are other builds. The
ThreadX adapter, which needs ThreadX's headers, is not read.

**The version** is CodeQL 2.27.7, its bundle for each language checked by
SHA-256. Another version has other queries and can find otherwise, so it
changes with a record. The results stay in the job's log and notices: none
goes to the repository's Security tab.

CodeQL is GitHub's and not free software. Its terms allow what is done here:
to analyze open-source code, and to make its databases in CI where that code
is hosted on GitHub.com.
