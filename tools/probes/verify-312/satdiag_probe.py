#!/usr/bin/env python3
"""VERIFY-312's probe: what fails of saturating_test at RX and at the
MSP430's large model, measured first.

    python3 tools/probes/verify-312/satdiag_probe.py named
    python3 tools/probes/verify-312/satdiag_probe.py rx VARIANT
    python3 tools/probes/verify-312/satdiag_probe.py msp430 MODEL

VERIFY-311's run 1 saw saturating_test fail at RX's three variants at
Release and RelWithDebInfo, its first case u64 (0, 1), and at the MSP430's
large model at Debug, its first usize (2, CANON_USIZE_MAX); the test prints
the first case alone. At each build type of the leg, as its job builds it
(tools/renesas/renesas.py, tools/msp430/msp430.py: their support, CMake and
their simulator), the probe runs the test; where it fails, the log shows
the code of its functions of the width that failed (objdump -d); then
satdiag.c runs: the test again, its main renamed, and every operation at
each width's edge pairs compared with the reference, each disagreeing case
with the operation and the values, and what the pointer width's product
computes on the way. satdiag.c is compiled and linked as CMake builds
saturating_test there (its flags.make and link.txt), without -Werror.
Report-only: it fails only if it cannot build at all (no compiler, CMake
does not configure). The file steps says whether it runs ("named" prints
it for the job); when it does not, the job skips the toolchain and posts
that it did not run."""
import os
import re
import shlex
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
for d in ('cortexm', 'msp430', 'renesas'):
    sys.path.insert(0, os.path.join(ROOT, 'tools', d))
import cortexm  # noqa: E402
import msp430   # noqa: E402
import renesas  # noqa: E402

OUT = 'satdiag_out'
STEPS = os.path.join(HERE, 'steps')
TEST = 'saturating_test'
SATDIAG = os.path.join(HERE, 'satdiag.c')
LIMIT = 600          # seconds a program, under the simulator
SHOWN = 8            # DIAG lines in a notice
LISTED = 8000        # lines of disassembly in the log, at most, a binary
# The functions whose code the log shows where the test fails, by family,
# in the test's binary and in satdiag's: those of the width that failed
# (u64's subtraction at RX, usize's product at the MSP430), their
# adapters and the header's functions where not inlined, the reference
# and what it inlines, the checks, satdiag's pieces (h_*) and candidate;
# GCC's clones (.constprop.0, .isra.0) with them. A name is matched
# without the underscore RX's GCC puts before C names (VERIFY-313: the
# first run matched none). Where none is found, main, into which -O3
# inlines.
FUNCTIONS = {
    'rx': re.compile(r'^(u_(add|sub|mul)_u64|saturating_(add|sub|mul)_u64|ref_u(add|sub|mul)'
                     r'|w_\w+|check_unsigned|diag_unsigned|h_\w+)(\.\w+)*$'),
    'msp430': re.compile(r'^(u_mul_usize|saturating_mul_usize|ref_umul|check_unsigned'
                         r'|test_examples|diag_usize_\w+|cand_mul_usize|h_\w+)(\.\w+)*$'),
}


def notice(title, text):
    text = text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{text}')


def enabled():
    if not os.path.exists(STEPS):
        return True
    with open(STEPS) as f:
        words = [w for line in f for w in line.split('#', 1)[0].split()]
    return 'run' in words


def variables(path):
    """flags.make's assignments: C_DEFINES, C_INCLUDES, C_FLAGS."""
    out = {}
    with open(path) as f:
        for line in f:
            m = re.match(r'^(\w+) = (.*)$', line.rstrip('\n'))
            if m:
                out[m.group(1)] = m.group(2)
    return out


def build_satdiag(b):
    """satdiag.c built as CMake builds the test in b: (binary, None), or
    (None, the first lines of the error)."""
    d = os.path.join(b, 'CMakeFiles', TEST + '.dir')
    v = variables(os.path.join(d, 'flags.make'))
    with open(os.path.join(d, 'link.txt')) as f:
        link = shlex.split(f.read().strip())
    flags = [a for a in shlex.split(' '.join(v.get(k, '') for k in ('C_DEFINES', 'C_INCLUDES',
                                                                       'C_FLAGS')))
             if a != '-Werror']
    obj = os.path.join(b, 'satdiag.o')
    exe = os.path.join(b, 'satdiag')
    r = subprocess.run([link[0], *flags, '-c', SATDIAG, '-o', obj], cwd=b,
                       capture_output=True, text=True)
    if r.returncode != 0:
        return None, (r.stdout + r.stderr).strip().splitlines()[:3]
    objs = [i for i, a in enumerate(link) if a.endswith(TEST + '.c.obj') or a.endswith(TEST + '.c.o')]
    outs = [i for i, a in enumerate(link[:-1]) if a == '-o']
    if len(objs) != 1 or len(outs) != 1:
        return None, ['link.txt: no one object and one -o: ' + ' '.join(link)[:200]]
    link[objs[0]] = obj
    link[outs[0] + 1] = exe
    r = subprocess.run(link, cwd=b, capture_output=True, text=True)
    if r.returncode != 0:
        return None, (r.stdout + r.stderr).strip().splitlines()[:3]
    return exe, None


def disassembly(cc, binary, functions):
    """The code of the functions binary has of those named, each from its
    symbol over its size (nm -S), as objdump -d gives it, LISTED lines at
    most: no line of the listing ends a function early."""
    nm = re.sub(r'gcc$', 'nm', cc)
    objdump = re.sub(r'gcc$', 'objdump', cc)
    try:
        r = subprocess.run([nm, '-S', '--defined-only', binary], capture_output=True, text=True,
                           errors='replace')
    except OSError as e:
        return [f'{os.path.basename(nm)}: {e.strerror}']
    if r.returncode != 0:
        return [f'{os.path.basename(nm)}: exit {r.returncode}'] + r.stderr.splitlines()[:3]
    found, mains = [], []
    for line in r.stdout.splitlines():
        p = line.split()
        if len(p) != 4 or p[2] not in ('t', 'T'):
            continue
        name = p[3][1:] if p[3].startswith('_') else p[3]
        where = (int(p[0], 16), int(p[1], 16), p[3])
        if functions.match(name):
            found.append(where)
        elif name == 'main':
            mains.append(where)
    out = []
    for addr, size, name in sorted(found) or mains:
        try:
            d = subprocess.run([objdump, '-d', '--no-show-raw-insn', f'--start-address={addr:#x}',
                                f'--stop-address={addr + size:#x}', binary],
                               capture_output=True, text=True, errors='replace')
        except OSError as e:
            return out + [f'{os.path.basename(objdump)}: {e.strerror}']
        out.append(f'{name}: {size} bytes at {addr:#x}')
        out.extend(l for l in d.stdout.splitlines()
                   if re.match(r'^\s*[0-9a-f]+:\s', l) or re.match(r'^[0-9a-f]+ <', l))
    if len(out) > LISTED:
        out = out[:LISTED] + [f'... {len(out) - LISTED} more lines']
    return out or ['(no function of the list found)']


def listing(title, what, cc, binary, family):
    print(f'::group::{title}: the code of {what} ({os.path.basename(cc)[:-3]}objdump -d)')
    for line in disassembly(cc, binary, FUNCTIONS[family]):
        print(line)
    print('::endgroup::')


def described(got):
    """A run's outcome: the test's, as its job names it; satdiag's own
    exit status is 0 whatever it found, its findings being its lines."""
    if got['outcome'] == 'passes':
        return 'passes'
    if got['outcome'] == 'times-out':
        return f'times out at {LIMIT} s'
    return f'fails {got["fails"]}, exit {got["rc"]}'


def ran(got):
    if got['outcome'] == 'times-out':
        return f'times out at {LIMIT} s'
    return f'exit {got["rc"]}'


def leg(tool, name, build, link):
    env = tool.environment(name, link)
    b = tool.configure_and_build(name, build, OUT, env)
    tests = [t for t in cortexm.listed(b) if t['name'] == TEST]
    if not tests:
        raise RuntimeError(f'{name} {build}: CTest lists no {TEST}')
    t = tests[0]
    title = f'satdiag {name} {build}'
    if not os.path.exists(t['command'][-1]):
        why = tool.why_not_built(b, TEST, env)
        line = f'{TEST} not built: {"; ".join(why)}'
        print(line)
        notice(title, line)
        return
    got = tool.run_test(t, LIMIT)
    head = f'{TEST} {described(got)}' + (f' ({"; ".join(got["fail_lines"][:3])})'
                                          if got['fail_lines'] else '')
    family = 'msp430' if tool is msp430 else 'rx'
    # The compiler of link.txt, its nm and objdump beside it.
    with open(os.path.join(b, 'CMakeFiles', TEST + '.dir', 'link.txt')) as f:
        cc = shlex.split(f.read().strip())[0]
    flags = variables(os.path.join(b, 'CMakeFiles', TEST + '.dir', 'flags.make')).get('C_FLAGS', '')
    print(f'--- {title}: C_FLAGS {flags}')
    if got['outcome'] != 'passes':
        listing(title, "the test's functions", cc, t['command'][-1], family)
    exe, err = build_satdiag(b)
    if exe is None:
        line = f'{head}; satdiag not built: {"; ".join(err)}'
        print(line)
        notice(title, line)
        return
    if got['outcome'] != 'passes':
        listing(title, "satdiag's functions", cc, exe, family)
    d = tool.run_test({'command': t['command'][:-1] + [exe], 'cwd': t['cwd']}, LIMIT, keep=400)
    diag = [x for x in d['tail'] if x.startswith('DIAG ')]
    print(f'--- {title}: {head}; satdiag {ran(d)}')
    for x in d['fail_lines'] + d['tail']:
        print('    ' + x)
    bad = [x for x in diag if re.search(r'\): function ', x)]
    counts = [x[5:] for x in diag if re.search(r'^DIAG (?!candidate)\w+: of \d+ pairs, ', x) and
              not re.search(r'add 0, sub 0, mul 0 disagree', x)]
    product = [x[len('DIAG usize product: '):] for x in diag if x.startswith('DIAG usize product: ')]
    pieces = [x[5:] for x in diag if re.match(r'^DIAG (usize|u64 sub) pieces ', x)]
    candidate = [x[len('DIAG candidate: '):] for x in diag if x.startswith('DIAG candidate: ')]
    own = [x[5:] for x in diag if x.startswith('DIAG the test')]
    summary = (f'{head}; satdiag {ran(d)}, {"; ".join(own) or "no line of the test run"}; '
               + ('disagreeing: ' + '; '.join(counts) if counts else 'every width agrees')
               + f'; candidate: {"; ".join(candidate) or "no line"}'
               + ('; first cases: ' + '; '.join(x[5:] for x in bad[:SHOWN]) if bad else ''))
    notice(title, summary)
    notice(title + ' pieces', '; '.join(pieces) or 'no line')
    if tool is msp430:
        notice(title + ' product', '; '.join(product) or 'no line')


def main(argv):
    if argv[:1] == ['named']:
        print(f'run={"true" if enabled() else "false"}')
        return 0
    if len(argv) != 2 or argv[0] not in ('rx', 'msp430'):
        print(__doc__)
        return 2
    family, name = argv
    tool = renesas if family == 'rx' else msp430
    names = renesas.VARIANTS if family == 'rx' else msp430.MODELS
    if name not in names or (family == 'rx' and not name.startswith('rx')):
        print(__doc__)
        return 2
    if not enabled():
        notice(f'satdiag {name}', 'not run: tools/probes/verify-312/steps does not say run')
        return 0
    os.makedirs(OUT, exist_ok=True)
    try:
        link = tool.support(name, OUT)
        for build in cortexm.BUILDS:
            leg(tool, name, build, link)
    except RuntimeError as e:
        print(f'::error title=satdiag {name}::{e}')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
