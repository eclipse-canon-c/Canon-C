#!/usr/bin/env python3
"""
misra.py -- the misra job's findings against their pins (VERIFY-068).

The misra job (3 · Static analysis & coverage, analysis.yml) runs
cppcheck's MISRA addon on the library's headers and counts the real
findings: those outside canary/, whose three intentional violations test
the instrument. Since VERIFY-068 each real finding is argued in
docs/deviations.md: a deviation (MISRA-DEV-nnn), or a finding of
cppcheck's that is not a violation (MISRA-TOOL-nnn). tools/misra/pins.txt
holds them by file and rule: how many, and the record that argues them.

    python3 tools/misra/misra.py report unix64 REPORT unix32 REPORT
                                         the job's reports against the pins
    python3 tools/misra/misra.py pin unix64 REPORT unix32 REPORT
                                         write pins.txt from them
    python3 tools/misra/misra.py check   pins.txt is well formed, and each
                                         line names a record that exists

The job reads the library as two platforms of Cppcheck's, unix64 and
unix32 (VERIFY-334), one report each. A pin with a platform's name after
its record is that platform's alone; the others hold for both.

report prints, for each platform, each file and rule whose count is not its
pin's, a finding with no pin, and a pin with no finding, then one notice
line; it exits 1 on a difference, which fails the misra job (enforced since
VERIFY-068's run 3), 0 otherwise, and 2 when a report cannot be read. pin
keeps each pair's record and writes `?` for a pair new to the file, which
check refuses until a record is named. 8 · Records runs check
(records.yml). A count changes only with a record that says why.

Pinned by file and rule, not by line: an edit that moves a finding keeps
its pin, and a finding that comes where one of the same rule went, in the
same file, is not seen. cppcheck reports at most one MISRA finding per
line, so a fix can bring up another at the same line (docs/misra-campaign.md,
"Counts are lower bounds"): the comparison shows it as a new pair or count.
"""
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'pins.txt')
DEVIATIONS = os.path.join(ROOT, 'docs', 'deviations.md')
PLATFORMS = ('unix64', 'unix32')     # Cppcheck's names, the misra job's (VERIFY-334)
ENFORCE = True    # VERIFY-068 run 3: report-only before it

FINDING = re.compile(
    r'^(?P<path>[^\s:][^:]*):(?P<line>\d+):(?P<col>\d+): \w+: .*'
    r'\[misra-(?:c2012-)?(?P<rule>[^\]]+)\]\s*$')
RECORD = re.compile(r'^(MISRA-(?:DEV|TOOL|CFG|SCAN)-\d{3})$')


def rel(path):
    """A report's path, from the repository's root."""
    full = os.path.normpath(path if os.path.isabs(path) else os.path.join(ROOT, path))
    r = os.path.relpath(full, ROOT)
    return r.replace(os.sep, '/')


def rule_key(rule):
    """Sort rules as numbers: 2.3 before 10.3; words after."""
    parts = rule.split('.')
    if all(p.isdigit() for p in parts):
        return (0, [int(p) for p in parts], rule)
    return (1, [], rule)


def read_report(path):
    """The real findings of a report, {(file, rule): count}, and the canary's count."""
    try:
        with open(path, errors='replace') as f:
            lines = f.read().split('\n')
    except OSError as e:
        print(f'misra.py: cannot read {path}: {e}')
        sys.exit(2)
    found, canary = {}, 0
    for line in lines:
        m = FINDING.match(line.strip())
        if not m:
            continue
        f = rel(m.group('path'))
        if f.startswith('canary/'):
            canary += 1
            continue
        key = (f, m.group('rule'))
        found[key] = found.get(key, 0) + 1
    return found, canary


def read_pins():
    """{(file, rule, platform or None): (count, record)}, and the problems
    reading the file."""
    pins, problems = {}, []
    if not os.path.exists(PINS):
        return pins, ['tools/misra/pins.txt: missing']
    with open(PINS) as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            cells = text.split()
            if (len(cells) not in (4, 5) or not cells[2].isdigit() or int(cells[2]) < 1
                    or (len(cells) == 5 and cells[4] not in PLATFORMS)):
                problems.append(f'pins.txt:{n}: not "file rule count record", or with a '
                                f'platform after it: {line.strip()}')
                continue
            platform = cells[4] if len(cells) == 5 else None
            key = (cells[0], cells[1], platform)
            if key in pins or (platform and key[:2] + (None,) in pins) or (
                    not platform and any(key[:2] + (p,) in pins for p in PLATFORMS)):
                problems.append(f'pins.txt:{n}: {cells[0]} {cells[1]} pinned twice')
                continue
            pins[key] = (int(cells[2]), cells[3])
    return pins, problems


def of_platform(pins, platform):
    """The pins of a platform: {(file, rule): (count, record)}."""
    return {k[:2]: v for k, v in pins.items() if k[2] in (None, platform)}


def write_pins(found, records):
    """found, {(file, rule, platform or None): count}."""
    width = max([len(k[0]) for k in found] + [4])
    with open(PINS, 'w') as out:
        out.write('# The misra job\'s real findings, by file and rule (VERIFY-068): how\n'
                  '# many, and the record in docs/deviations.md that argues them. A\n'
                  '# platform\'s name after the record: at that platform alone (VERIFY-334).\n'
                  '# Written by `misra.py pin`; a count changes only with a record that\n'
                  '# says why.\n'
                  '#\n')
        out.write(f'# {"file":<{width - 2}}  {"rule":<7}  {"count":>5}  record\n')
        for key in sorted(found, key=lambda k: (k[0], rule_key(k[1]), k[2] or '')):
            out.write(f'{key[0]:<{width}}  {key[1]:<7}  {found[key]:>5}  '
                      f'{records.get(key[:2], "?")}{"  " + key[2] if key[2] else ""}\n')


def report(platform, path):
    found, canary = read_report(path)
    pins, problems = read_pins()
    pins = of_platform(pins, platform)
    print(f'{platform}:')
    for p in problems:
        print(p)
    diffs = []
    for key in sorted(set(found) | set(pins), key=lambda k: (k[0], rule_key(k[1]))):
        n = found.get(key, 0)
        if key not in pins:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), no pin')
        elif n != pins[key][0]:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), pinned {pins[key][0]} ({pins[key][1]})')
    total = sum(found.values())
    pinned = sum(c for c, _ in pins.values())
    for key in sorted(found, key=lambda k: (k[0], rule_key(k[1]))):
        record = pins[key][1] if key in pins else 'no pin'
        print(f'{key[0]} {key[1]}: {found[key]}  {record}')
    if diffs or problems:
        print(f'Not as pinned: {len(diffs)} difference(s)')
        for d in diffs:
            print('  ' + d)
        head = f'not as pinned: {len(diffs)} difference(s): ' + '; '.join(diffs)
    else:
        head = f'as pinned: {total} real finding(s) in {len(found)} file and rule pair(s)'
    print(f'Real findings {total} (pinned {pinned}); canary {canary}')
    print(f'::notice title=misra pins {platform}::{head}')
    return 1 if (ENFORCE and (diffs or problems)) else 0


def pin(reports):
    """reports, {platform: path}, one of each platform."""
    by_platform = {p: read_report(path)[0] for p, path in reports.items()}
    pins, _ = read_pins()
    records = {k[:2]: r for k, (_, r) in pins.items()}
    found = {}
    for key in set().union(*by_platform.values()):
        counts = {p: f.get(key, 0) for p, f in by_platform.items()}
        if len(set(counts.values())) == 1:
            found[key + (None,)] = counts[PLATFORMS[0]]
        else:
            found.update({key + (p,): n for p, n in counts.items() if n})
    write_pins(found, records)
    new = {k[:2] for k in found if k[:2] not in records}
    print(f'wrote tools/misra/pins.txt: {len(found)} line(s)'
          + (f'; {len(new)} new pair(s) need a record' if new else ''))
    return 0


def check():
    pins, problems = read_pins()
    with open(DEVIATIONS) as f:
        headings = set(re.findall(r'^## (MISRA-[A-Z]+-\d{3}):', f.read(), re.M))
    for (f, rule, _), (_, record) in sorted(pins.items(), key=lambda kv: kv[0][:2]):
        if not RECORD.match(record):
            problems.append(f'{f} {rule}: no record named ({record})')
        elif record not in headings:
            problems.append(f'{f} {rule}: {record} is not a heading of docs/deviations.md')
        if not os.path.exists(os.path.join(ROOT, f)):
            problems.append(f'{f} {rule}: no such file')
    for p in problems:
        print(p)
    totals = '; '.join(f'{p}, {len(q)} pair(s), {sum(c for c, _ in q.values())} finding(s)'
                       for p in PLATFORMS for q in [of_platform(pins, p)])
    print(f'pins: {totals}; {len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    pairs = dict(zip(argv[2::2], argv[3::2]))
    if len(argv) == 2 + 2 * len(PLATFORMS) and tuple(sorted(pairs)) == tuple(sorted(PLATFORMS)):
        if argv[1] == 'report':
            return max([report(p, pairs[p]) for p in PLATFORMS])
        if argv[1] == 'pin':
            return pin(pairs)
    if len(argv) == 2 and argv[1] == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
