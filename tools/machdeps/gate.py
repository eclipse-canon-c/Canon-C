#!/usr/bin/env python3
"""tools/machdeps/gate.py PIN [WP_OUTPUT]  (run from the repository root)

The gate of the proofs at machine models, in 10 · Machine models and in
11 · Proofs: machine models: the proved line of WP's output, and the names of
the goals that it leaves, must be those of the pin file, one of
tools/machdeps/pins/, which check_pins.py checks on every push. Until
VERIFY-423 each of the three jobs had these questions as lines of shell.

What a pin file says, a line each:
  proved P / T        WP's summary line
  typed_...           a goal that WP leaves, by name
  slow typed_...      a goal that a prover finds in most of its 120 seconds, so
                      that one run has it and the next does not. Either is as
                      pinned. The proved line counts it among those left, and a
                      record argues it, as each of them (VERIFY-423)
  measured VERIFY-N   the record changes the unit's goals and has its push
                      measure them: a difference is printed and does not fail
                      (VERIFY-385)

Exit status 1 on a difference, on a Failed, Failure, Invalid or Stepout verdict,
and without WP's summary line.
"""
import re
import sys


def read_pin(path):
    """(proved, total, names left, the slow ones among them, the record that has
    them measured or None); raises ValueError if a line says none of the above."""
    proved, names, slow, measured = None, [], [], None
    with open(path, encoding='utf-8') as fh:
        for line in fh:
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            m = re.fullmatch(r'proved (\d+) / (\d+)', line)
            if m:
                if proved is not None:
                    raise ValueError('two proved lines')
                proved = (int(m.group(1)), int(m.group(2)))
                continue
            m = re.fullmatch(r'(slow )?(typed[A-Za-z0-9_]*)', line)
            if m:
                names.append(m.group(2))
                slow += [m.group(2)] if m.group(1) else []
                continue
            m = re.fullmatch(r'measured (VERIFY-\d+)', line)
            if not m:
                raise ValueError(f'unreadable line: {line!r}')
            measured = m.group(1)
    if proved is None:
        raise ValueError('no proved line')
    if proved[1] - proved[0] != len(names):
        raise ValueError(f'proved {proved[0]} / {proved[1]} but {len(names)} names')
    return proved[0], proved[1], names, slow, measured


def read_output(path):
    """WP's proved line as two numbers or None, the goals it leaves, and how many
    verdicts are neither a proof nor the want of one."""
    with open(path, encoding='utf-8', errors='replace') as fh:
        text = fh.read()
    lines = re.findall(r'^\[wp\] Proved goals: *(\d+) / (\d+)', text, re.M)
    left = re.findall(r'^\[wp\] \[(?:Timeout|Unknown)\] (?:Goal )?(\S+)', text, re.M)
    bad = re.findall(r'^\[wp\] \[(?:Failed|Failure|Invalid|Stepout)\]', text, re.M)
    return tuple(int(n) for n in lines[-1]) if lines else None, set(left), len(bad)


def main(pin, output='wp_output.txt'):
    proved, total, names, slow, measured = read_pin(pin)
    got, left, bad = read_output(output)
    found = sorted(set(slow) - left) if got else []     # a slow goal that this run has
    want, names = (proved + len(found), total), set(names) - set(found)
    said = []
    if got != want:
        said.append(f'proved {got[0]} / {got[1]}' if got else 'no summary line of WP\'s')
        said[-1] += f', pinned {want[0]} / {want[1]} ({pin})'
    if bad:
        said.append(f'{bad} Failed, Invalid or Stepout verdict(s)')
    if left != names:
        said.append(f'the unproved goals are not {pin}\'s (< pinned, > this run):\n'
                    + '\n'.join([f'< {n}' for n in sorted(names - left)] + [f'> {n}' for n in sorted(left - names)]))
    print('\n'.join('FAIL: ' + x for x in said)
          or f'PASS: proved {got[0]} / {got[1]}, and the {len(left)} unproved goals of {pin}')
    for n in slow:
        print(f'slow: {n}: ' + ('found' if n in found else 'not found') + ' in this run; either is as pinned')
    if said and measured and got and not bad:
        print(f'MEASURED, not held ({measured}): proved {got[0]} / {got[1]}, unproved {len(left)}')
        return 0
    return 1 if said else 0


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:]))
