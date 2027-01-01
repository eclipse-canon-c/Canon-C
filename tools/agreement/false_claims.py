#!/usr/bin/env python3
"""tools/agreement/false_claims.py  (run from the repository's root)

VERIFY-440: no prover proves what is false.

A goal counts as proved when one of the three provers says so. For most goals two
of them or all three do, each alone, which this workflow counts; for a few one
alone does. What one says alone rests on that one being right, and an older
Alt-Ergo than CI's, 2.0.0, was not: it proved `(n + 1) % a == n % a + 1`. So each of CI's
three is given, alone, the statements of false_claims.h: seven, each false, of
masks and of rests by a size that is no number yet, at a usize of 64 bits
(x86_64) and of 32 (Cortex-M4). It has 30 seconds for each.

It prints for each run which of the seven are left. Exit status: how many were
proved, and how many runs did not say of each of the seven what became of it.
"""
import os
import re
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import agreement  # noqa: E402  (how WP's report is read)

CLAIMS = os.path.join('tools', 'agreement', 'false_claims.h')
MODELS = (('x86_64', []),
          ('cortex_m4', ['-machdep', os.path.join('tools', 'machdeps', 'machdep_cortex_m4.yaml'),
                         '-enums', 'gcc-short-enums']))


def main():
    with open(os.path.join(ROOT, CLAIMS), encoding='utf-8') as f:
        names = re.findall(r'\bcheck lemma (\w+):', f.read())
    proved = silent = 0
    for model, machdep in MODELS:
        for prover in ('alt-ergo', 'z3', 'cvc5'):
            report = os.path.abspath(f'false_{model}_{prover}.json')
            if os.path.exists(report):
                os.remove(report)
            cmd = ['frama-c', '-wp', *machdep, '-wp-model', 'Typed+Cast', '-wp-prover', prover, '-wp-timeout', '30',
                   '-wp-prop', ','.join(names), '-wp-report-json', report,
                   '-cpp-extra-args=-I core/primitives -I core -I . -DCANON_NO_REQUIRE -DNDEBUG', CLAIMS]
            p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors='replace')
            goals = agreement.load(report)[0] if os.path.exists(report) else {}
            said = {n: next((ok for g, (ok, _) in goals.items() if g.endswith(f'_lemma_{n}')), None) for n in names}
            wrong = [n for n in names if said[n]]
            none = [n for n in names if said[n] is None]
            proved += len(wrong)
            silent += bool(none or p.returncode)
            print(f'{model}, {prover} alone: {len(names) - len(wrong) - len(none)} of {len(names)} left'
                  + (f'; PROVED, AND FALSE: {", ".join(wrong)}' if wrong else '')
                  + (f'; exit status {p.returncode}, nothing said of {", ".join(none) or "none"}' if none or p.returncode else ''))
            if none or p.returncode:
                print('\n'.join('  | ' + x for x in (p.stdout + p.stderr).splitlines()[-20:]))
    line = (f'{len(names)} false statements, each prover alone at {len(MODELS)} widths: {proved} proved'
            + (f'; {silent} run(s) without an answer' if silent else ''))
    print(line)
    print(f'::notice title=false claims::{line}')
    return min(proved + silent, 125)


if __name__ == '__main__':
    sys.exit(main())
