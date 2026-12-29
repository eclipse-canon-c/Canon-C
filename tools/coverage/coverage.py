#!/usr/bin/env python3
"""
coverage.py -- the conditions each file covers, against their pins (VERIFY-382).

The job `coverage` of 3 · Static analysis & coverage (analysis.yml) builds
the tests and the cover TUs with GCC 14's -fcondition-coverage, and gcov
counts the outcomes of each file's conditions: each condition true and false
where it alone decides (MC/DC). The job writes them as a table, one line per
file: the file, the outcomes covered, the outcomes it has.

tools/coverage/pins.txt holds the same, and, for a file with an outcome left,
the record of docs/deviations.md that argues it. A macro's conditions are in
the file that uses it: a cover TU of vmacros/coverage/ or, for result, its
driver.

    python3 tools/coverage/coverage.py report TABLE
        the run's table against the pins, a line for each difference and one
        notice; exit 1 on a difference where ENFORCE says so, 2 when the
        table cannot be read
    python3 tools/coverage/coverage.py check
        pins.txt is well formed and in order, each file exists, and each file
        with an outcome left names a record

8 · Records runs check, and tools/doc_tables.py compares the tables of
docs/traceability.md with the pins. A count changes with a record that says
why. Measured first (VERIFY-382), as every pin here was, and held since
VERIFY-384, the author's choice: a file that is not as pinned fails the job.
"""
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'pins.txt')
ENFORCE = True     # VERIFY-384; VERIFY-382 measured


def read_pins():
    """{file: (covered, outcomes, record or None)}, and what is wrong with the file."""
    pins, problems = {}, []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            p = line.split()
            if not p or line.startswith('#'):
                continue
            if len(p) != 4 or not (p[1].isdigit() and p[2].isdigit()):
                problems.append(f'pins.txt:{n}: not a file, two counts and a record')
                continue
            if p[0] in pins:
                problems.append(f'pins.txt:{n}: {p[0]} twice')
            pins[p[0]] = (int(p[1]), int(p[2]), None if p[3] == '-' else p[3])
    return pins, problems


def total(rows):
    a, b = (sum(v[k] for v in rows.values()) for k in (0, 1))
    return f'{a} / {b} ({100.0 * a / b:.1f}%)' if b else 'none'


def report(path):
    pins, problems = read_pins()
    try:
        with open(path, encoding='utf-8') as f:
            rows = {p[0]: (int(p[1]), int(p[2])) for p in (ln.split('\t') for ln in f if ln.strip())}
    except (OSError, ValueError, IndexError) as e:
        print(f'coverage.py: cannot read {path}: {e}')
        return 2
    for name in sorted(set(rows) | set(pins)):
        got, pin = rows.get(name), pins.get(name)
        if got is None:
            problems.append(f'{name}: pinned {pin[0]} / {pin[1]}, and not measured')
        elif pin is None:
            problems.append(f'{name}: {got[0]} / {got[1]}, and no pin')
        elif got != pin[:2]:
            problems.append(f'{name}: {got[0]} / {got[1]}, pinned {pin[0]} / {pin[1]}')
    for p in problems:
        print(f'  {p}')
    level = 'error' if ENFORCE and problems else 'notice'
    said = f'not as pinned: {len(problems)} difference(s): ' + '; '.join(problems[:5]) if problems else 'as pinned'
    print(f'::{level} title=coverage pins::{said}: {len(rows)} files, MC/DC {total(rows)}'
          + ('' if ENFORCE else '; measured, not held'))
    return 1 if ENFORCE and problems else 0


def check():
    pins, problems = read_pins()
    with open(os.path.join(ROOT, 'docs', 'deviations.md'), encoding='utf-8') as f:
        records = set(re.findall(r'^## ((?:VERIFY|MCDC)-\d{3})\b', f.read(), re.M))
    for name, (a, b, record) in pins.items():
        if not os.path.exists(os.path.join(ROOT, name)):
            problems.append(f'{name}: no such file')
        if a > b:
            problems.append(f'{name}: {a} of {b}')
        if (a < b) != (record is not None):
            problems.append(f'{name}: {b - a} outcome(s) left, and the record is {record or "none"}')
        if record and record not in records:
            problems.append(f'{name}: docs/deviations.md has no record {record}')
    if list(pins) != sorted(pins):
        problems.append('pins.txt: its files are not in order')
    for p in problems:
        print(p)
    print(f'coverage pins: {len(pins)} files, MC/DC {total(pins)}; {len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if len(argv) == 3 and argv[1] == 'report':
        return report(argv[2])
    if len(argv) == 2 and argv[1] == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
