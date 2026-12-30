#!/usr/bin/env python3
"""
eva_string_probe.py -- VERIFY-393's probe: what stops Frama-C 29's Eva in cstr_join().

14 · Eva's util.c stopped at every machine model, after cstr_join()'s analysis, with

    Unexpected error (File "src/plugins/eva/domains/cvalue/builtins_string.ml",
    line 261, characters 12-18: Assertion failed)

Frama-C 25's file has the same assertion at the same line: Eva's search for a
string's end, in a state it knows nothing of. Its Inout plug-in reads each
assertion and loop invariant of a function once the function is done, in the
states Eva kept. The probe asks whether that is it: whether Eva stops where one
of these asks for strlen in the state the function began in, and nowhere else.

It runs Eva

- on eight small programs, each as `frama-c -eva FILE` and nothing else;
- on tools/eva/programs/util.c, with 14 · Eva's command at x86_64
  (tools/eva/eva.py): with cstr_join()'s two loop invariants of that kind for Eva
  to read, as they were until VERIFY-393, in a copy of util/str/str_join.h
  (u0_read); and as it is, where only WP reads them (u1_control).

    python3 tools/probes/verify-393/eva_string_probe.py

For each it prints whether Eva finishes or stops, and for one that stops, the
error, the end of Frama-C's output and the last call Eva names. One notice each
goes to notices_evastring.txt, each one's whole output to evaerror_out/.
Report-only: it exits 0, or 1 if a program cannot be set up. The rest is
VERIFY-066's (tools/probes/verify-066/eva_error_probe.py).
"""
import os
import shutil
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'verify-066'))
import eva_error_probe as probe  # noqa: E402
from eva_error_probe import ROOT, eva  # noqa: E402

SMALL = [
    ('t0_pre', "a loop invariant with strlen as the function began"),
    ('t1_here', 'with strlen now'),
    ('t2_ensures', 'strlen as it began, in the contract only'),
    ('t3_assert', 'strlen as it began, in an assertion'),
    ('t4_byte', 'a character as it began, in a loop invariant'),
    ('t5_string', 'valid_read_string as it began, in a loop invariant'),
    ('t6_label', 'strlen at a label in the body'),
    ('t7_library', "cstr_join()'s two, for a table of two texts"),
]
HEADER = os.path.join('util', 'str', 'str_join.h')
READ = 'CANON_WP_STEP_('


def read_copy():
    """A copy of the headers in which Eva reads cstr_join()'s loop invariants."""
    root = tempfile.mkdtemp(prefix='eva_string_probe_')
    for d in ('core', 'semantics', 'data', 'util', os.path.join('tools', 'eva', 'programs')):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(root, d))
    path = os.path.join(root, HEADER)
    with open(path, encoding='utf-8') as f:
        lines = f.read().split('\n')
    n = 0
    for i, l in enumerate(lines):
        if l.lstrip().startswith(('loop invariant texts: ' + READ, 'loop invariant the_sep: ' + READ)) and l.endswith(');'):
            lines[i] = l.replace(READ, '(', 1)
            n += 1
            print('u0_read | ' + lines[i].strip())
    if n != 2:
        raise SystemExit(f"{HEADER}: {n} of cstr_join()'s two loop invariants found")
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines))
    return root


def util(name, what, root):
    csv_path = os.path.join(probe.OUT, name + '.csv')
    cmd = eva.eva_command('util', 'x86_64', csv_path)
    code, text, seconds = probe.frama_c(cmd, root)
    s = eva.summarize('util', 'x86_64', text, eva.parse_csv(csv_path), seconds, code)
    probe.outcome(name, what, cmd, root, code, text, seconds,
                  summary=None if (s.get('aborted') or s.get('functions') is None) else s)
    for d in eva.details(s):
        print(d)


def main():
    os.makedirs(probe.OUT, exist_ok=True)
    for name, what in SMALL:
        probe.small(name, what, 'verify-393')
    util('u0_read', "util.c, Eva reading cstr_join()'s two", read_copy())
    util('u1_control', 'util.c as it is', ROOT)
    with open('notices_evastring.txt', 'w') as f:
        for l in probe.OUTCOMES:
            f.write(f'::notice title=Eva string probe::{l}\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
