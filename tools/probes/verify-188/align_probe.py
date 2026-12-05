#!/usr/bin/env python3
"""
align_probe.py -- VERIFY-188's probe (to-do item '36): which alignment
checks QEMU's user mode makes at each target the CI emulates, and which a
processor makes where one is at hand.

VERIFY-150 found the first gap: on GitHub's arm64 runner, CompCert's
diag_test stops with a bus error that QEMU never raised, because QEMU's
AArch64 translator leaves the stack pointer's alignment check out. A test
green under QEMU is green under QEMU's checks. align_probe.c makes the
accesses an architecture may require aligned, one a test, each in a child
that reports its fault or the value it read.

    python3 tools/probes/verify-188/align_probe.py named
        prints run=true or run=false, from the file steps next to this
        script, for the workflow to skip the install when it says no.

    python3 tools/probes/verify-188/align_probe.py run LEG
        LEG x86_64, on ubuntu-24.04: align_probe.c built static by each
        target's GCC from Ubuntu's archive and run under qemu-<arch>, as the
        CI runs its tests there: aarch64, arm (armhf), ppc, s390x and
        riscv64; and built by the runner's GCC and run on its processor.
        LEG aarch64, on ubuntu-24.04-arm: built by the runner's GCC and run
        on its Arm processor and under qemu-aarch64; and built by
        arm-linux-gnueabihf-gcc and run on the processor, where it can run
        32-bit code, and under qemu-arm.

        Each run's lines go to the log, and a notice gives them, the tests
        grouped by outcome, with the QEMU version or the processor. Its
        files go to align_out/. Report-only: it scores nothing, and exits 1
        only if a build fails, or a run ends without its last line; a
        32-bit run the processor cannot start is reported, not failed.

Run from the repository's root.
"""
import os
import platform
import re
import subprocess
import sys

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, 'align_probe.c')
STEPS = os.path.join(HERE, 'steps')
OUT = 'align_out'
CUT = 3800
CROSS = [('aarch64', 'aarch64-linux-gnu-gcc', 'qemu-aarch64'),
         ('arm', 'arm-linux-gnueabihf-gcc', 'qemu-arm'),
         ('ppc', 'powerpc-linux-gnu-gcc', 'qemu-ppc'),
         ('s390x', 's390x-linux-gnu-gcc', 'qemu-s390x'),
         ('riscv64', 'riscv64-linux-gnu-gcc', 'qemu-riscv64')]
# Each leg's runs: (target, compiler, emulator or None for the processor).
LEGS = {
    'x86_64': [(t, cc, q) for t, cc, q in CROSS] + [('x86_64', 'gcc', None)],
    'aarch64': [('aarch64', 'gcc', None), ('aarch64', 'gcc', 'qemu-aarch64'),
                ('arm', 'arm-linux-gnueabihf-gcc', None),
                ('arm', 'arm-linux-gnueabihf-gcc', 'qemu-arm')],
}


def notice(title, msg):
    msg = msg if len(msg) <= CUT else msg[:CUT - 8] + ' [cut]'
    esc = msg.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{esc}', flush=True)


def enabled():
    if not os.path.exists(STEPS):
        return True
    with open(STEPS) as f:
        words = [w for line in f for w in line.split('#', 1)[0].split()]
    return 'run' in words


def first_line(cmd):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
        return (r.stdout or r.stderr).strip().split('\n')[0]
    except (OSError, subprocess.TimeoutExpired) as e:
        return f'({e})'


def processor():
    """What the runner's processor is, from /proc/cpuinfo."""
    try:
        with open('/proc/cpuinfo') as f:
            text = f.read()
    except OSError:
        return platform.machine()
    def field(name):
        m = re.search(r'^' + re.escape(name) + r'\s*:\s*(.*)$', text, re.M)
        return m.group(1).strip() if m else None
    if field('model name'):
        return f'{platform.machine()}, {field("model name")}'
    parts = [f'{k} {field(k)}' for k in ('CPU implementer', 'CPU part', 'CPU architecture')
             if field(k)]
    feats = (field('Features') or '').split()
    keep = [x for x in feats if x in ('atomics', 'uscat', 'lrcpc', 'ilrcpc', 'sve', 'sve2')]
    return (f'{platform.machine()}, ' + ', '.join(parts)
            + (f'; features {" ".join(keep)}' if keep else '')
            + f'; {len(feats)} features in all')


def binfmt():
    """The QEMU handlers binfmt_misc has, which would run a foreign binary
    started directly under QEMU, not on the processor."""
    d = '/proc/sys/fs/binfmt_misc'
    try:
        names = sorted(n for n in os.listdir(d) if 'qemu' in n)
    except OSError:
        return 'binfmt_misc not readable'
    found = []
    for n in names:
        try:
            with open(os.path.join(d, n)) as f:
                state = f.readline().strip()
        except OSError:
            state = '?'
        found.append(f'{n} {state}')
    return 'binfmt_misc: ' + (', '.join(found) if found else 'no qemu handler')


def build(target, cc):
    exe = os.path.join(OUT, f'align_{target}_{cc.replace("-", "_")}')
    cmd = [cc, '-static', '-O1', '-Wall', '-Wextra', '-o', exe, SRC]
    print(f'\n=== build {target}: ' + ' '.join(cmd), flush=True)
    r = subprocess.run(cmd, capture_output=True, text=True)
    for line in (r.stdout + r.stderr).splitlines():
        print('    ' + line)
    print(f'    {cc}: ' + first_line([cc, '--version']))
    return exe if r.returncode == 0 else None


def run(target, exe, emulator):
    cmd = ([emulator] if emulator else []) + [exe]
    how = f'under {emulator}' if emulator else 'on the processor'
    print(f'\n=== {target} {how}: ' + ' '.join(cmd), flush=True)
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
        out, status = r.stdout + r.stderr, r.returncode
    except (OSError, subprocess.TimeoutExpired) as e:
        out, status = '', f'could not start: {e}'
    for line in out.splitlines():
        print('    ' + line)
    print(f'    status {status}')
    results = []
    for line in out.splitlines():
        m = re.match(r'^(.+?): (ok|SIG\w+ code -?\d+ \(\w+\)|killed by signal \d+|exit \d+)', line)
        if m:
            results.append((m.group(1), m.group(2)))
    done = 'done' in out.splitlines()
    m = re.search(r'^arch \S+, uname (\S+),', out, re.M)
    machine = m.group(1) if m else '?'
    return how, results, done, status, machine


def grouped(results):
    by = {}
    for name, outcome in results:
        by.setdefault(outcome, []).append(name)
    return '; '.join(f'{k}: ' + ', '.join(v) for k, v in by.items())


def main(argv):
    if argv[:1] == ['named']:
        print(f'run={"true" if enabled() else "false"}')
        return 0
    if len(argv) != 2 or argv[0] != 'run' or argv[1] not in LEGS:
        print(__doc__)
        return 2
    leg = argv[1]
    if not enabled():
        notice(f'align probe {leg}', 'not run: tools/probes/verify-188/steps does not say run')
        return 0
    os.makedirs(OUT, exist_ok=True)
    cpu = processor()
    print(f'leg {leg}: {cpu}')
    failed, built = [], {}
    for target, cc, emulator in LEGS[leg]:
        if (target, cc) not in built:
            built[(target, cc)] = build(target, cc)
        exe = built[(target, cc)]
        if exe is None:
            failed.append(f'{target}: {cc} failed')
            continue
        how, results, done, status, machine = run(target, exe, emulator)
        where = (first_line([emulator, '--version']) if emulator
                 else cpu if target == leg else f'{cpu}; {binfmt()}')
        where += f'; uname {machine}'
        if not done:
            text = f'{target} {how}: did not finish ({status})'
            if emulator or target == leg:
                failed.append(text)
            notice(f'align probe {target} {how}', f'{text}; {where}'
                   + (f'\n{grouped(results)}' if results else ''))
            continue
        notice(f'align probe {target} {how}',
               f'{target} {how} ({where}): {len(results)} tests\n{grouped(results)}')
    for f in failed:
        print(f'::error title=align probe::{f}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
