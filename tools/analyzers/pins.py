#!/usr/bin/env python3
"""
pins.py -- the compilers' analyzers' findings against their pins (VERIFY-159).

Three jobs of 3 · Static analysis & coverage (analysis.yml) run a
compiler's own analyzer on every test: `gcc -fanalyzer` (VERIFY-156),
`msvc /analyze` (VERIFY-157) and `clang --analyze` (VERIFY-160). Each
writes its findings as a table, one line per finding: where it is ("lib",
the library; "test", the tests; "outside", a header outside the
repository, a system's), its file, its line and its kind (GCC's
-Wanalyzer- kind, MSVC's warning code, or Clang's checker). Since VERIFY-159
each finding in the repository is argued in docs/deviations.md, and
tools/analyzers/pins.txt holds them by analyzer, file and kind: how many,
and the record that argues them. Findings outside the repository are the
job's to list, and are not pinned.

    python3 tools/analyzers/pins.py report ANALYZER FINDINGS
        a job's findings against the pins: exit 1 on a difference, which
        fails the job, 2 when the findings cannot be read
    python3 tools/analyzers/pins.py check
        pins.txt is well formed, each file exists, and each line names a
        record of docs/deviations.md

report prints each file and kind with its count and record, then each pair
whose count is not its pin's, each finding with no pin and each pin with
no finding, and one notice line. 8 · Records runs check. A count changes
only with a record that says why.

Pinned by file and kind, not by line, as tools/misra/ pins: an edit that
moves a finding keeps its pin, and a finding that comes where one of the
same kind went, in the same file, is not seen. GCC's analyzer explores a
test file's paths within a budget, so an edit to a test can move which of
its sites it reports (VERIFY-159 measured it); the comparison then shows
the new pair or count, and the record of that edit says why.
"""
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'pins.txt')
DEVIATIONS = os.path.join(ROOT, 'docs', 'deviations.md')
ANALYZERS = ('gcc', 'msvc', 'clang')    # clang since VERIFY-160
WHERE = ('lib', 'test', 'outside')
RECORD = re.compile(r'^VERIFY-\d{3}$')
ENFORCE = True    # VERIFY-159


def read_findings(path):
    """The findings in the repository, {(file, kind): count}, and how many lie outside it."""
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            lines = f.read().splitlines()
    except OSError as e:
        print(f'pins.py: cannot read {path}: {e}')
        sys.exit(2)
    found, outside = {}, 0
    for n, line in enumerate(lines, 1):
        if not line.strip():
            continue
        cells = line.split('\t')
        if len(cells) != 4 or cells[0] not in WHERE or not cells[2].isdigit():
            print(f'pins.py: {path}:{n}: not "where file line kind": {line}')
            sys.exit(2)
        if cells[0] == 'outside':
            outside += 1
            continue
        key = (cells[1], cells[3])
        found[key] = found.get(key, 0) + 1
    return found, outside


def read_pins():
    """{(analyzer, file, kind): (count, record)}, and the problems reading the file."""
    pins, problems = {}, []
    if not os.path.exists(PINS):
        return pins, ['tools/analyzers/pins.txt: missing']
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            cells = text.split()
            if (len(cells) != 5 or cells[0] not in ANALYZERS
                    or not cells[3].isdigit() or int(cells[3]) < 1):
                problems.append(f'pins.txt:{n}: not "analyzer file kind count record": {line.strip()}')
                continue
            key = (cells[0], cells[1], cells[2])
            if key in pins:
                problems.append(f'pins.txt:{n}: {" ".join(key)} pinned twice')
                continue
            pins[key] = (int(cells[3]), cells[4])
    return pins, problems


def report(analyzer, path):
    if analyzer not in ANALYZERS:
        print(f'pins.py: no analyzer {analyzer}; {", ".join(ANALYZERS)}')
        return 2
    found, outside = read_findings(path)
    every, problems = read_pins()
    pins = {(f, k): v for (a, f, k), v in every.items() if a == analyzer}
    for p in problems:
        print(p)
    for key in sorted(found):
        record = pins[key][1] if key in pins else 'no pin'
        print(f'{key[0]} {key[1]}: {found[key]}  {record}')
    diffs = []
    for key in sorted(set(found) | set(pins)):
        n = found.get(key, 0)
        if key not in pins:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), no pin')
        elif n != pins[key][0]:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), pinned {pins[key][0]} ({pins[key][1]})')
    total = sum(found.values())
    if diffs or problems:
        print(f'Not as pinned: {len(diffs)} difference(s)')
        for d in diffs:
            print('  ' + d)
        head = f'not as pinned: {len(diffs)} difference(s): ' + '; '.join(diffs)
    else:
        head = (f'as pinned: {total} finding(s) in the repository, '
                f'{len(found)} file and kind pair(s)')
    print(f'In the repository {total} (pinned {sum(c for c, _ in pins.values())}); '
          f'outside it {outside}, not pinned')
    print(f'::notice title={analyzer} pins::{head}')
    return 1 if (ENFORCE and (diffs or problems)) else 0


def check():
    pins, problems = read_pins()
    with open(DEVIATIONS, encoding='utf-8') as f:
        headings = set(re.findall(r'^## (VERIFY-\d{3}):', f.read(), re.M))
    for (analyzer, path, kind), (count, record) in sorted(pins.items()):
        if not RECORD.match(record):
            problems.append(f'{analyzer} {path} {kind}: no record named ({record})')
        elif record not in headings:
            problems.append(f'{analyzer} {path} {kind}: {record} is not a heading of docs/deviations.md')
        if not os.path.exists(os.path.join(ROOT, path)):
            problems.append(f'{analyzer} {path} {kind}: no such file')
    for p in problems:
        print(p)
    print(f'pins: {len(pins)} pair(s), {sum(c for c, _ in pins.values())} finding(s); '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if len(argv) == 4 and argv[1] == 'report':
        return report(argv[2], argv[3])
    if len(argv) == 2 and argv[1] == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
