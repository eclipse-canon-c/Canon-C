#!/usr/bin/env python3
"""tools/machdeps/families.py  (run from the repository root)

The families of 7 · Proofs: -CC, for the job there that proves them at the
Cortex-M4 (VERIFY-433). A family is a row of that workflow's matrix, and is
written once: this reads the rows and prints them as GitHub takes a matrix from
the output of a job, `families=[{...}, ...]`. A row that it cannot read, or that
says no driver, model or budget, fails it.
"""
import json
import os
import re
import sys

WORKFLOW = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..',
                        '.github', 'workflows', 'proofs-cc.yml')
KEYS = ('family', 'driver', 'model', 'budget', 'timeout', 'fct', 'prop', 'extra')
NUMBERS = ('budget', 'timeout')


def rows():
    """Each family's row, in the workflow's order; raises ValueError."""
    with open(WORKFLOW, encoding='utf-8') as fh:
        lines = re.findall(r'^ *- \{ family: .*$', fh.read(), re.M)
    out = []
    for line in lines:
        m = re.fullmatch(r' *- \{ (.*) \}', line)
        said = {k: a or b.strip() for k, a, b in
                re.findall(r'(\w+): (?:"([^"]*)"|([^",]+))', m.group(1))} if m else {}
        if any(k not in said for k in KEYS[:4]):
            raise ValueError(f'unreadable row: {line.strip()[:120]}')
        out.append({k: int(said[k]) if k in NUMBERS else said[k] for k in KEYS if k in said})
    if not out:
        raise ValueError('no row of a family')
    return out


def main():
    try:
        print('families=' + json.dumps(rows(), separators=(',', ':')))
    except ValueError as err:
        print(f'::error title=families::{err}')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
