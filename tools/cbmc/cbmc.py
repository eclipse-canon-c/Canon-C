#!/usr/bin/env python3
"""
cbmc.py -- the headers' functions under CBMC, the bounded model checker,
each against what it computes, for every input (VERIFY-214 to VERIFY-217).

Frama-C's WP proves the contracts, and CBMC checks the same functions by
another method: it turns a claim about C code into a SAT problem, bit for
bit, over every value of its inputs, and decides it. Each unit below is a
file of harnesses, harness_<function>, one for each function of its
header: the function's arguments nondeterministic, its contract's
`requires` assumed, and what it computes asserted from a statement written
there, not from its `ensures` nor its code (each file says how):

    tools/cbmc/bits.c      core/primitives/bits.h's eighteen functions
                           (VERIFY-214)
    tools/cbmc/checked.c   core/primitives/checked.h's thirty (VERIFY-215)
    tools/cbmc/compare.c   core/primitives/compare.h's twenty-four
                           comparators (VERIFY-216)
    tools/cbmc/ptr.c       core/primitives/ptr.h's twenty-one functions,
                           its pointers into an object of any size
                           below 2^56 bytes, CBMC's offsets (VERIFY-217)

Each harness of bits.c and checked.c runs on two paths, the header as GCC
compiles it, its builtins, which CBMC models, and with the header's
FORCE_FALLBACK macro, the portable code WP proves; compare.h and ptr.h
have no builtin, and one path, "portable". Each with CBMC's checks of
undefined behaviour beside the harness's own claims: FLAGS, and a unit's
own, ptr.c's of pointer arithmetic. Not --conversion-check, which also
reports a conversion to an unsigned type, which C defines (modulo), and so
reports bits_bswap16's fallback, whose cast to u16 of an int above 65535
its contract states; nor --unsigned-overflow-check, unsigned arithmetic
wrapping by C's rule. CBMC solves with MiniSat, its own; a run SOLVERS
names solves with Z3, Ubuntu's z3 package, which decides in seconds the
wider multiplications MiniSat does not in ten minutes (VERIFY-215, the
author's choice), and ptr_elem's index times its element size, which
MiniSat does not in three (VERIFY-217). A run UNDECIDED names is not
run: no solver tried decides it within minutes, and its record, which
must name the harness, says which were tried and for how long; WP and the
tests hold it.

A property SET_ASIDE names is CBMC's false report, set aside strictly
(VERIFY-217, the author's choice): its harness is verified when exactly
those properties fail and every other holds, and one of them holding is a
problem, the entry stale. CBMC 5.95.1 reports every negative pointer
difference as a signed overflow: its test of an overflow of p - q is
exactly p < q, while the difference it computes is right, and ptr_diff
returns negative differences by its contract. CBMC decides each property
apart, a failed one not assumed after it, so the harness's own claim still
holds for every pair of pointers. The record must name the property.

A harness passes when CBMC says "VERIFICATION SUCCESSFUL", within TIMEOUT
seconds. Each unit's control_false_claim, a false claim, must fail on
each path, with its one property: a run where CBMC finds nothing wrong
there means nothing. Every function of a header must have its harness,
and every harness a function.

    python3 tools/cbmc/cbmc.py run tools/cbmc/bits.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/checked.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/compare.c
    python3 tools/cbmc/cbmc.py run tools/cbmc/ptr.c
    python3 tools/cbmc/cbmc.py check

"run" writes each harness's output to cbmc_out/, run from the repository's
root, and fails on a harness not verified, a control not refuted, or a
function without its harness. "check" is 8 · Records': each header's
functions and its unit's harnesses, one for one; each UNDECIDED, SOLVERS
and SET_ASIDE entry naming a harness of its unit and a path; each
UNDECIDED run's record naming its harness, and each SET_ASIDE property's
record naming the property.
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
# compare.h includes "core/primitives/types.h", from the repository's root.
INCLUDES = ['-I', os.path.join(ROOT, 'core', 'primitives'), '-I', os.path.join(ROOT, 'core'),
            '-I', ROOT]
# Each unit: the header whose functions it holds, its paths, and its own
# checks beside FLAGS.
UNITS = {
    'tools/cbmc/bits.c': {
        'header': 'core/primitives/bits.h',
        'paths': {'builtins': [], 'fallback': ['-DCANON_BITS_FORCE_FALLBACK']},
    },
    'tools/cbmc/checked.c': {
        'header': 'core/primitives/checked.h',
        'paths': {'builtins': [], 'fallback': ['-DCANON_CHECKED_FORCE_FALLBACK']},
    },
    'tools/cbmc/compare.c': {
        'header': 'core/primitives/compare.h',
        'paths': {'portable': []},
    },
    'tools/cbmc/ptr.c': {
        'header': 'core/primitives/ptr.h',
        'paths': {'portable': []},
        'flags': ['--pointer-overflow-check', '--pointer-primitive-check'],
    },
}
FLAGS = ['--bounds-check', '--pointer-check', '--signed-overflow-check',
         '--undefined-shift-check', '--div-by-zero-check',
         '--unwind', '65', '--unwinding-assertions']
# The runs solved with Z3 (VERIFY-215, VERIFY-217): (unit, path, harness).
SOLVERS = {
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u32'): ['--z3'],
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_u32'): ['--z3'],
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul'): ['--z3'],
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_u64'): ['--z3'],
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_elem'): ['--z3'],
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_elem_const'): ['--z3'],
}
# The runs not run, each with the record that measured them (VERIFY-215).
UNDECIDED = {
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_u64'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'builtins', 'harness_checked_mul_isize'): 'VERIFY-215',
    ('tools/cbmc/checked.c', 'fallback', 'harness_checked_mul_isize'): 'VERIFY-215',
}
# The properties CBMC reports false, each with its record (VERIFY-217):
# (unit, path, harness) -> {property: record}.
SET_ASIDE = {
    ('tools/cbmc/ptr.c', 'portable', 'harness_ptr_diff'): {'ptr_diff.overflow.1': 'VERIFY-217'},
}
RECORDS = os.path.join(ROOT, 'docs', 'deviations.md')
HARNESS = re.compile(r'^void (harness_(\w+))\(void\)', re.M)
CONTROL = re.compile(r'^void (control_\w+)\(void\)', re.M)
FUNCTION = re.compile(r'^static inline [^(]*?\b(\w+)\(', re.M)
FAILED_PROPERTY = re.compile(r'^\[(.+?)\] (.*): FAILURE$', re.M)
COUNT = re.compile(r'\*\* (\d+) of (\d+) failed')


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)


def first_line(cmd):
    try:
        r = sh(cmd)
    except OSError:
        return f'{cmd[0]}: not found'
    text = (r.stdout or r.stderr).strip()
    return text.splitlines()[0] if r.returncode == 0 and text else f'{cmd[0]}: not found'


def package(name):
    r = sh(['dpkg-query', '-W', '-f=${Version}', name])
    version = r.stdout.strip() if r.returncode == 0 else ''
    return f'{name} package {version}' if version else f'{name} package: not installed'


def versions(unit):
    out = [f'cbmc {first_line([CBMC, "--version"])}', package('cbmc'),
           f'its preprocessor: {first_line(["gcc", "--version"])}']
    if any(k[0] == unit for k in SOLVERS):
        out += [first_line(['z3', '--version']), package('z3')]
    return out


def functions(header):
    with open(os.path.join(ROOT, header), encoding='utf-8') as f:
        return FUNCTION.findall(f.read())


def harnesses(unit):
    with open(os.path.join(ROOT, unit), encoding='utf-8') as f:
        text = f.read()
    return HARNESS.findall(text), CONTROL.findall(text)


def record_text(rid):
    with open(RECORDS, encoding='utf-8') as f:
        text = f.read()
    m = re.search(rf'(?ms)^## {re.escape(rid)}:.*?(?=^## VERIFY-|\Z)', text)
    return m.group(0) if m else ''


def problems_of(unit):
    """A function of the header without its harness, a harness of no
    function, or a SOLVERS, UNDECIDED or SET_ASIDE entry naming no harness
    or path of the unit; an UNDECIDED run whose record does not name its
    harness, a SET_ASIDE property whose record does not name it."""
    header, paths = UNITS[unit]['header'], UNITS[unit]['paths']
    funcs = functions(header)
    found, _ = harnesses(unit)
    named = [fn for _, fn in found]
    names = [name for name, _ in found]
    out = [f'{fn}: {header} has it, {unit} has no harness_{fn}' for fn in funcs if fn not in named]
    out += [f'harness_{fn}: {header} has no {fn}' for fn in named if fn not in funcs]
    for table, what in ((SOLVERS, 'SOLVERS'), (UNDECIDED, 'UNDECIDED'), (SET_ASIDE, 'SET_ASIDE')):
        for u, path, name in table:
            if u == unit and (path not in paths or name not in names):
                out.append(f'{what}: {path} {name} is not a path and harness of {unit}')
    for (u, path, name), rid in UNDECIDED.items():
        if u == unit and f'`{name}`' not in record_text(rid):
            out.append(f'UNDECIDED: {path} {name}: {rid} does not name `{name}`')
        if u == unit and (u, path, name) in SOLVERS:
            out.append(f'{path} {name}: both in SOLVERS and UNDECIDED')
        if u == unit and (u, path, name) in SET_ASIDE:
            out.append(f'{path} {name}: both in SET_ASIDE and UNDECIDED')
    for (u, path, name), props in SET_ASIDE.items():
        for prop, rid in props.items():
            if u == unit and f'`{prop}`' not in record_text(rid):
                out.append(f'SET_ASIDE: {path} {name}: {rid} does not name `{prop}`')
    return out, funcs, found


def run_one(unit, path, name):
    """One harness on one path: (verified, failed and total properties,
    failing properties, seconds), its output written to OUT. With
    properties set aside, verified when exactly those fail."""
    start = time.time()
    cmd = [CBMC, *INCLUDES, *UNITS[unit]['paths'][path], *FLAGS, *UNITS[unit].get('flags', []),
           *SOLVERS.get((unit, path, name), []), '--function', name, os.path.join(ROOT, unit)]
    try:
        r = sh(cmd, timeout=TIMEOUT)
        text, timed_out = r.stdout + r.stderr, False
    except subprocess.TimeoutExpired as e:
        text = ''.join(x.decode('utf-8', 'replace') if isinstance(x, bytes) else (x or '')
                       for x in (e.stdout, e.stderr))
        timed_out = True
    seconds = round(time.time() - start, 1)
    stem = os.path.splitext(os.path.basename(unit))[0]
    with open(os.path.join(OUT, f'{stem}-{path}-{name}.log'), 'w', encoding='utf-8') as f:
        f.write(' '.join(cmd) + '\n\n' + text)
    counts = COUNT.findall(text)
    failed, total = (int(counts[-1][0]), int(counts[-1][1])) if counts else (None, None)
    aside = SET_ASIDE.get((unit, path, name), {})
    failures = FAILED_PROPERTY.findall(text)
    if aside:
        ids = sorted(p for p, _ in failures)
        verified = not timed_out and bool(counts) and ids == sorted(aside) and failed == len(aside)
        failing = [f'{p}: {d}' for p, d in failures if p not in aside]
        failing += [f'{p}: set aside ({rid}), but it holds' for p, rid in aside.items()
                    if p not in ids]
    else:
        verified = not timed_out and 'VERIFICATION SUCCESSFUL' in text and failed == 0
        failing = [f'{p}: {d}' for p, d in failures]
    if timed_out:
        failing.append(f'stopped at {TIMEOUT} s')
    elif not counts:
        failing.append('no result: ' + (text.strip().splitlines() or ['no output'])[-1])
    return verified, failed, total, failing, seconds


def run(unit):
    header = os.path.basename(UNITS[unit]['header'])
    os.makedirs(OUT, exist_ok=True)
    for v in versions(unit):
        print(v)
    print('Flags: ' + ' '.join(FLAGS + UNITS[unit].get('flags', [])))
    problems, funcs, found = problems_of(unit)
    _, controls = harnesses(unit)
    if not controls:
        problems.append(f'{unit} has no control_ harness')
    needed = [CBMC] + (['z3'] if any(k[0] == unit for k in SOLVERS) else [])
    missing = [n for n in needed if not shutil.which(n)]
    if missing:
        print(f'::error title=cbmc {header}::{", ".join(missing)} must be on the PATH')
        return 1
    for path in UNITS[unit]['paths']:
        t0 = time.time()
        verified, rows, undecided, with_z3, aside = 0, [], [], 0, []
        for name, _ in found:
            if (unit, path, name) in UNDECIDED:
                undecided.append(name)
                print(f'{path} {name}: not run, undecided ({UNDECIDED[(unit, path, name)]})')
                continue
            ok, failed, total, failing, seconds = run_one(unit, path, name)
            solver = ' '.join(SOLVERS.get((unit, path, name), [])) or 'MiniSat'
            with_z3 += (unit, path, name) in SOLVERS
            verified += ok
            rows.append((name, ok, seconds))
            props = SET_ASIDE.get((unit, path, name), {})
            print(f'{path} {name}: {"VERIFIED" if ok else "NOT VERIFIED"}'
                  f'{f" but for {len(props)} set aside" if props else ""}, '
                  f'{failed} of {total} properties failed, {solver}, {seconds} s')
            for prop, rid in props.items():
                print(f'    set aside: {prop}, CBMC\'s false report ({rid})')
                if ok:
                    aside.append(f'{name}\'s {prop}')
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
        line = (f'cbmc {header} {path}: {verified} of {len(found) - len(undecided)} harnesses '
                f'verified, one for each of its {len(funcs)} functions')
        if undecided:
            line += f' but {len(undecided)} undecided ({", ".join(undecided)})'
        if with_z3:
            line += f'; {with_z3} solved with Z3'
        if aside:
            records = sorted({rid for k, v in SET_ASIDE.items() if k[:2] == (unit, path)
                              for rid in v.values()})
            line += (f'; {len(aside)} propert{"y" if len(aside) == 1 else "ies"} set aside, '
                     f'CBMC\'s false report ({", ".join(aside)}; {", ".join(records)})')
        line += (f'; the control {"refuted" if len(refuted) == len(controls) else "NOT refuted"}; '
                 f'the slowest {slowest[0]}, {slowest[2]} s; {minutes:.1f} minutes')
        print(line)
        print(f'::notice title=cbmc {header} {path}::{line}')
    if problems:
        for p in problems:
            print('  ' + p)
        print(f'::error title=cbmc {header}::{len(problems)} problem(s): ' + '; '.join(problems[:4]))
        return 1
    return 0


def check():
    problems, lines = [], []
    for unit, spec in UNITS.items():
        p, funcs, found = problems_of(unit)
        problems += p
        if not harnesses(unit)[1]:
            problems.append(f'{unit} has no control_ harness')
        lines.append(f'{len(funcs)} functions of {spec["header"]}, {len(found)} harnesses')
    if not os.path.exists(os.path.join(HERE, 'README.md')):
        problems.append('tools/cbmc/README.md: no such file')
    for p in problems:
        print('  ' + p)
    aside = sum(len(v) for v in SET_ASIDE.values())
    print(f'cbmc check: {"; ".join(lines)}; {len(SOLVERS)} run(s) with Z3, '
          f'{len(UNDECIDED)} undecided, {aside} propert{"y" if aside == 1 else "ies"} set aside; '
          f'{len(problems)} problem(s)')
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
