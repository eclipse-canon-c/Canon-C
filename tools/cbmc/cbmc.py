#!/usr/bin/env python3
"""
cbmc.py -- bits.h's functions under CBMC, the bounded model checker, each
against its full specification for every input (VERIFY-214).

Frama-C's WP proves bits.h's contracts, but some of them state less than
the functions compute: popcount's, clz's, ctz's, ffs's and fls's give a
range, and bits.h says their full specification is left to testing and
fuzzing. CBMC decides a claim about C code by turning it into a SAT
problem, bit for bit, over every value of its inputs. tools/cbmc/bits.c
has a harness for each of bits.h's functions, harness_<function>: its
arguments nondeterministic, its contract's `requires` assumed, and what it
computes asserted bit by bit. This runs each harness on two paths:

    builtins   bits.h as GCC compiles it: GCC's builtins (CANON_BITS_GNUC),
               which CBMC models
    fallback   -DCANON_BITS_FORCE_FALLBACK: the portable code, which WP
               proves

with CBMC's checks of undefined behaviour beside the harness's own claims:
FLAGS. Not --conversion-check, which also reports a conversion to an
unsigned type, which C defines (modulo), and so reports bits_bswap16's
fallback, whose cast to u16 of an int above 65535 its contract states;
nor --unsigned-overflow-check, unsigned arithmetic wrapping by C's rule.
A harness passes when CBMC says "VERIFICATION SUCCESSFUL", within TIMEOUT
seconds. control_false_claim, a false claim about bits_clz, must fail on
each path, with its one property: a run where CBMC finds nothing wrong
there means nothing. Every function of bits.h must have its harness, and
every harness a function.

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py check

"run" writes each harness's output to cbmc_out/, run from the repository's
root, and fails on a harness not verified, a control verified, or a
function without its harness. "check" is 8 · Records': the functions of
bits.h and the harnesses of bits.c, one for one.
"""
import os
import re
import shutil
import subprocess
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = 'cbmc_out'
TIMEOUT = 600         # seconds a harness
CBMC = 'cbmc'
# Each harness file, and the header whose functions it holds.
UNITS = {'tools/cbmc/bits.c': 'core/primitives/bits.h'}
INCLUDES = ['-I', os.path.join(ROOT, 'core', 'primitives'), '-I', os.path.join(ROOT, 'core')]
PATHS = {'builtins': [], 'fallback': ['-DCANON_BITS_FORCE_FALLBACK']}
FLAGS = ['--bounds-check', '--pointer-check', '--signed-overflow-check',
         '--undefined-shift-check', '--div-by-zero-check',
         '--unwind', '65', '--unwinding-assertions']
HARNESS = re.compile(r'^void (harness_(\w+))\(void\)', re.M)
CONTROL = re.compile(r'^void (control_\w+)\(void\)', re.M)
FUNCTION = re.compile(r'^static inline [^(]*?\b(\w+)\(', re.M)
FAILED_PROPERTY = re.compile(r'^\[(.+?)\] (.*): FAILURE$', re.M)
COUNT = re.compile(r'\*\* (\d+) of (\d+) failed')


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)


def first_line(cmd):
    r = sh(cmd)
    text = (r.stdout or r.stderr).strip()
    return text.splitlines()[0] if r.returncode == 0 and text else f'{cmd[0]}: not found'


def versions():
    r = sh(['dpkg-query', '-W', '-f=${Version}', 'cbmc'])
    package = r.stdout.strip() if r.returncode == 0 else ''
    return [f'cbmc {first_line([CBMC, "--version"])}',
            f'cbmc package {package}' if package else 'cbmc package: not installed',
            f'its preprocessor: {first_line(["gcc", "--version"])}']


def functions(header):
    with open(os.path.join(ROOT, header), encoding='utf-8') as f:
        return FUNCTION.findall(f.read())


def harnesses(unit):
    with open(os.path.join(ROOT, unit), encoding='utf-8') as f:
        text = f.read()
    return HARNESS.findall(text), CONTROL.findall(text)


def problems_of(unit):
    """A function of the header without its harness, or a harness of no
    function: the two lists must be the same."""
    header = UNITS[unit]
    funcs = functions(header)
    found, _ = harnesses(unit)
    named = [fn for _, fn in found]
    out = [f'{fn}: {header} has it, {unit} has no harness_{fn}' for fn in funcs if fn not in named]
    out += [f'harness_{fn}: {header} has no {fn}' for fn in named if fn not in funcs]
    return out, funcs, found


def run_one(unit, path, name):
    """One harness on one path: (verified, failed and total properties,
    failing properties, seconds), its output written to OUT."""
    start = time.time()
    cmd = [CBMC, *INCLUDES, *PATHS[path], *FLAGS, '--function', name, os.path.join(ROOT, unit)]
    try:
        r = sh(cmd, timeout=TIMEOUT)
        text, timed_out = r.stdout + r.stderr, False
    except subprocess.TimeoutExpired as e:
        text = ''.join(x.decode('utf-8', 'replace') if isinstance(x, bytes) else (x or '')
                       for x in (e.stdout, e.stderr))
        timed_out = True
    seconds = round(time.time() - start, 1)
    with open(os.path.join(OUT, f'{path}-{name}.log'), 'w', encoding='utf-8') as f:
        f.write(' '.join(cmd) + '\n\n' + text)
    counts = COUNT.findall(text)
    failed, total = (int(counts[-1][0]), int(counts[-1][1])) if counts else (None, None)
    verified = not timed_out and 'VERIFICATION SUCCESSFUL' in text and failed == 0
    failing = [f'{p}: {d}' for p, d in FAILED_PROPERTY.findall(text)]
    if timed_out:
        failing.append(f'stopped at {TIMEOUT} s')
    elif not counts:
        failing.append('no result: ' + (text.strip().splitlines() or ['no output'])[-1])
    return verified, failed, total, failing, seconds


def run(unit):
    header = UNITS[unit]
    os.makedirs(OUT, exist_ok=True)
    for v in versions():
        print(v)
    print('Flags: ' + ' '.join(FLAGS))
    problems, funcs, found = problems_of(unit)
    _, controls = harnesses(unit)
    if not controls:
        problems.append(f'{unit} has no control_ harness')
    if not shutil.which(CBMC):
        print(f'::error title=cbmc {os.path.basename(header)}::{CBMC} must be on the PATH')
        return 1
    for path in PATHS:
        t0 = time.time()
        verified, rows = 0, []
        for name, fn in found:
            ok, failed, total, failing, seconds = run_one(unit, path, name)
            verified += ok
            rows.append((name, ok, seconds))
            print(f'{path} {name}: {"VERIFIED" if ok else "NOT VERIFIED"}, '
                  f'{failed} of {total} properties failed, {seconds} s')
            for line in failing[:5]:
                print('    ' + line)
            if not ok:
                problems.append(f'{path}: {name} not verified' + (f' ({failing[0]})' if failing else ''))
        refuted = []
        for name in controls:
            ok, failed, total, failing, seconds = run_one(unit, path, name)
            print(f'{path} {name}: {"VERIFIED" if ok else "refuted"}, '
                  f'{failed} of {total} properties failed, {seconds} s')
            if not ok and failed == 1:
                refuted.append(name)
            else:
                problems.append(f'{path}: {name} not refuted by exactly one property, '
                                f'{failed} failed')
        slowest = max(rows, key=lambda r: r[2]) if rows else ('none', True, 0)
        minutes = (time.time() - t0) / 60
        line = (f'cbmc {os.path.basename(header)} {path}: {verified} of {len(found)} harnesses '
                f'verified, one for each of its {len(funcs)} functions; the control '
                f'{"refuted" if len(refuted) == len(controls) else "NOT refuted"}; '
                f'the slowest {slowest[0]}, {slowest[2]} s; {minutes:.1f} minutes')
        print(line)
        print(f'::notice title=cbmc {os.path.basename(header)} {path}::{line}')
    if problems:
        for p in problems:
            print('  ' + p)
        print(f'::error title=cbmc {os.path.basename(header)}::{len(problems)} problem(s): '
              + '; '.join(problems[:4]))
        return 1
    return 0


def check():
    problems, total_funcs, total_harnesses = [], 0, 0
    for unit, header in UNITS.items():
        p, funcs, found = problems_of(unit)
        problems += p
        total_funcs += len(funcs)
        total_harnesses += len(found)
        if not harnesses(unit)[1]:
            problems.append(f'{unit} has no control_ harness')
    if not os.path.exists(os.path.join(HERE, 'README.md')):
        problems.append('tools/cbmc/README.md: no such file')
    for p in problems:
        print('  ' + p)
    print(f'cbmc check: {total_funcs} functions of {", ".join(UNITS.values())}, '
          f'{total_harnesses} harnesses; {len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv == ['check']:
        return check()
    if len(argv) == 2 and argv[0] == 'run' and argv[1] in UNITS:
        return run(argv[1])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
