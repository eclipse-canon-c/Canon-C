#!/usr/bin/env python3
"""tools/gaisler/traps.py LOG -- the traps a program took on QEMU's SPARC,
from QEMU's log of them (-d int), on one line: how many of each, by name
and number, and the last three, each with the pc it was taken at, a trap
taken again and again at one pc counted once with its times
(tools/gaisler/bsp_diag.sh, VERIFY-273): a `ta 0` with traps off, which
QEMU's LEON3 takes as a request to stop, is logged until QEMU stops.
QEMU logs a trap as "N: NAME (v=TT)", then the processor's state, whose
first line is "pc: PC  npc: NPC"."""
import re
import sys

TRAP = re.compile(r'^\s*\d+: (.+) \(v=([0-9a-f]{2})\)\s*$')
PC = re.compile(r'^pc:\s*([0-9a-f]+)')


def summary(path):
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            lines = f.read().splitlines()
    except OSError as e:
        return f'no log of traps ({e.strerror})'
    traps = []
    for i, line in enumerate(lines):
        m = TRAP.match(line)
        if not m:
            continue
        pc = '?'
        for following in lines[i + 1:i + 4]:
            p = PC.match(following.strip())
            if p:
                pc = p.group(1)
                break
        traps.append((m.group(1), m.group(2), pc))
    counts = {}
    for name, tt, _ in traps:
        key = f'{name} (v={tt})'
        counts[key] = counts.get(key, 0) + 1
    runs = []
    for trap in traps:
        if runs and runs[-1][0] == trap:
            runs[-1][1] += 1
        else:
            runs.append([trap, 1])
    each = ', '.join(f'{n} {key}' for key, n in counts.items()) or 'none'
    last = ', '.join(f'{name} (v={tt}) at {pc}' + (f' x{n}' if n > 1 else '')
                     for (name, tt, pc), n in runs[-3:]) or 'none'
    return f'{len(traps)} trap(s): {each}; the last: {last}'


if __name__ == '__main__':
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    print(summary(sys.argv[1]))
